#!/bin/bash
# Finish only the staged, locally built RainMuseum Shipping copy.
# Xcode can substitute the engine's marketing version and a debug entitlement.
set -euo pipefail
cd "$(dirname "$0")/.."
app="${1:?Specify the game built with Unreal/package.sh}"
info="$app/Contents/Info.plist"
test -x "$app/Contents/MacOS/RainMuseum-Mac-Shipping"
test "$(/usr/bin/plutil -extract CFBundleIdentifier raw "$info")" = local.sevalin.rainmuseum
/usr/bin/codesign --verify --deep --strict "$app"
/usr/bin/codesign -dv "$app" 2>&1 | /usr/bin/grep -F 'Signature=adhoc' >/dev/null
settings="$PWD/Unreal/RainMuseum/Build/Mac/Resources"
version=$(/usr/bin/plutil -extract CFBundleShortVersionString raw "$settings/Info.Template.plist")
test -n "$version"
/usr/bin/grep -Fx "ProjectVersion=$version" Unreal/RainMuseum/Config/DefaultGame.ini >/dev/null
/usr/bin/plutil -replace CFBundleShortVersionString -string "$version" "$info"
/usr/bin/codesign --force --sign - --timestamp=none --entitlements "$settings/RainClient.entitlements" "$app"
/usr/bin/codesign --verify --strict --deep "$app"
printf '本地试玩签名已核验 · %s\n' "$version"

