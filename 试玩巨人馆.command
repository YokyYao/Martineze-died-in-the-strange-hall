#!/bin/bash
# Run the checked-out East Island game without a cooked build or a model server.
set -euo pipefail
cd "$(dirname "$0")"
export LC_ALL=en_US.UTF-8
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
project="$PWD/Unreal/RainMuseum/RainMuseum.uproject"
editor="$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
builder="$ue/Engine/Build/BatchFiles/Mac/Build.sh"
asset="$PWD/Unreal/RainMuseum/Content/Archive"
fail(){ printf '\n%s\n\n' "$1" >&2;exit 1; }
if [[ "$(uname -s)" != Darwin || "$(uname -m)" != arm64 ]];then
    fail '本启动器在 Apple 芯片 Mac 上使用。请从原生终端运行。'
fi
[[ -x "$editor" && -x "$builder" ]] || fail '请先用 Epic Games Launcher 安装 UE 5.9。如果安装在其他目录，请按 README 设置 UE_ROOT。'
xcodebuild -version >/dev/null 2>&1 && xcrun --find metal >/dev/null 2>&1 || fail '需要完整 Xcode 和 Metal Toolchain。请先打开 Xcode 完成初始化，再到设置中选择命令行工具和 Metal 组件。'
for item in Maps/EastIsland.umap Actors/SK_Lover.uasset Actors/SK_Grasp.uasset Actors/SK_Finesse.uasset Meshes/SM_QuietCast.uasset Meshes/SM_TravellerTower.uasset Meshes/SM_Trace{0{0..9},10,11}Base.uasset Meshes/SM_Trace{02,03,04,06,09,10,11}Moving.uasset Meshes/SM_Maquette.uasset Sound/mech1.uasset Meshes/SM_CasePost.uasset Meshes/SM_ProofSection.uasset Meshes/SM_ProofTablet.uasset Meshes/SM_BlueStub.uasset Meshes/SM_Nora.uasset Recall/{stock,ink00,ink04,ink0{6..9},ink{10..13},ink{15..20},ink{22..27}}.leaf Recall/inscriptions.type Recall/mouth{35..37}.keys Recall/folio{0{0..9},{10..38}}.voice;do
    [[ -s "$asset/$item" ]] && [[ "$(stat -f %z "$asset/$item")" -gt 1000 ]] || fail "游戏资源缺失或不完整 ${item}，请下载整个仓库。"
done
echo 'UE 5.9、Xcode、Metal 与主要关卡资源已找到。'
if [[ "${1:-}" == --check ]];then exit 0;fi
if [[ "${1:-}" != --build-only ]];then /bin/bash Unreal/one_player.sh;fi
echo '正在编译原生游戏模块。首次启动还需编译着色器，请保留本窗口。'
"$builder" RainMuseumEditor Mac Development -Project="$project" -architecture=arm64 -MaxParallelActions="${RAIN_JOBS:-2}" -WaitMutex -NoHotReloadFromIDE
if [[ "${1:-}" == --build-only ]];then exit 0;fi
/bin/bash Unreal/one_player.sh
exec "$editor" "$project" /Game/Archive/Maps/EastIsland -game -NoSplash -NoLiveCoding -NoP4 -NoAnalytics -Windowed -ResX=1600 -ResY=900 "$@"
