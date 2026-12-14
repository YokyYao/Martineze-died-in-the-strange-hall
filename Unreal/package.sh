#!/bin/bash
# Local arm64 development or shipping build. Keep all staging and test captures separate from the shipped directory.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=en_US.UTF-8
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
project="$PWD/Unreal/RainMuseum/RainMuseum.uproject"
archive="${RAIN_ARCHIVE:-$PWD/tmp/ue/Packaged}"
jobs="${RAIN_JOBS:-2}"
build="${RAIN_CONFIG:-Development}"
if [[ "$build" != Development && "$build" != Shipping ]];then
  echo "Use Development or Shipping" >&2
  exit 2
fi
mkdir -p "$archive"
if [[ "${1:-}" != --archive-only ]];then
if [[ "${1:-}" != --cooked-targets ]]; then
  for tgt in RainMuseumEditor RainMuseum; do
    target="$build"
    if [[ "$tgt" == RainMuseumEditor ]];then target=Development;fi
    "$UE/Engine/Build/BatchFiles/Mac/Build.sh" "$tgt" Mac "$target" -Project="$project" -MaxParallelActions="$jobs" -WaitMutex -NoHotReloadFromIDE -architecture=arm64
  done
fi
"$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$project" -nop4 -platform=Mac -target=RainMuseum -clientconfig="$build" \
  -cook -stage -pak -NoCodeSign \
  -unattended -utf8output -nocompileeditor -map=/Game/Archive/Maps/EastIsland \
  -architecture=arm64 -additionalcookeroptions="-corelimit=7 -NoSound -NoSplash -NoAnalytics"
fi
# The default development archive can be the Binaries/Mac stub without the map or paks.
# Use the Xcode Stage output and enforce the presence of both containers.
exe=RainMuseum
if [[ "$build" == Shipping ]];then exe=RainMuseum-Mac-Shipping;fi
app="$PWD/Unreal/RainMuseum/Saved/StagedBuilds/Mac/$exe.app"
test -x "$app/Contents/MacOS/$exe"
for ext in pak utoc ucas;do
    test -s "$app/Contents/UE/RainMuseum/Content/Paks/RainMuseum-Mac.$ext"
done
release="$archive/Mac/RainMuseum.app"
mkdir -p "$archive/Mac"
if [[ -d "$release" ]]; then
  mv "$release" "$archive/Mac/previous-$(date +%s).app"
fi
ditto "$app" "$release"
codesign --verify --strict --deep "$release"
if [[ "$build" == Shipping ]];then
  /bin/bash Unreal/local-sign.sh "$release"
  # The optional actor inherits the app sandbox. No listener or network client is required.
  codesign --display --xml --entitlements - "$release" >"$archive/client.plist" 2>/dev/null
  /usr/bin/python3 -c 'import sys,plistlib; p=plistlib.load(open(sys.argv[1],"rb")); assert p.get("com.apple.security.app-sandbox") and not p.get("com.apple.security.network.client") and not p.get("com.apple.security.network.server") and not p.get("com.apple.security.get-task-allow")' "$archive/client.plist"
fi
echo "Local build verified in $release"
