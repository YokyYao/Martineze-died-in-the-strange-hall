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
files=(
    Maps/EastIsland.umap
    Actors/SK_Lover.uasset
    Actors/SK_Grasp.uasset
    Actors/SK_Finesse.uasset
    Meshes/SM_QuietCast.uasset
    Meshes/SM_TravellerTower.uasset
    Meshes/SM_Trace{0{0..9},10,11}Base.uasset
    Meshes/SM_Trace{02,03,04,06,09,10,11}Moving.uasset
    Meshes/SM_Maquette.uasset
    Sound/mech1.uasset
    Meshes/SM_CasePost.uasset
    Meshes/SM_ProofSection.uasset
    Meshes/SM_ProofTablet.uasset
    Meshes/SM_BlueStub.uasset
    Meshes/SM_Nora.uasset
    Recall/{stock,ink00,ink04,ink0{6..9},ink{10..13},ink{15..20},ink{22..27}}.leaf
    Recall/inscriptions.type
    Actors/SK_Offer{Temperance,Watch}.uasset
    Actors/{SK_PierCaller,SK_PierCaller_Skeleton}.uasset
    Recall/pier-call.keys
    Meshes/SM_{EntryCase,GalleryCase,PierOutside,PierInside}.uasset
    Meshes/SM_VP_{PacketShip,PacketRails,HeritageHull,Shipwright}.uasset
    Meshes/SM_{EastCrag,Landfall,SwellField,BowwashCurl,BowwashSpray}.uasset
    Swell/T_SwellShoals.uasset
    Meshes/SM_PacketOcular.uasset Materials/M_Ocular.uasset Fittings/T_KeelClear.uasset
    Materials/M_{Swell,BowwashCurl,BowwashSpray}.uasset
    Materials/Landfall/M_LF_{Basement,Bedding,Cove,Pine,Rubble,Skerry,Slip}.uasset
    Atelier/{M_AT_Dermis,M_AT_Flax,M_OfferChestnut,T_AT_GloveN,T_AT_GloveARM,T_AT_Dermis,T_AT_SkinN,T_AT_SkinARM,T_AT_Chestnut,T_AT_Cordovan}.uasset
    Materials/M_OfferCordovan.uasset
    VesselPatina/T_VP_{Casing,Casing_Normal,Coating,Relief,Response}.uasset
    Materials/VesselPatina/M_VP_{BlackLead,Body,Boiler,Bottle,Broadsides,Bronze,Bulwark,Clinker,Cream,Deadlight,DeckInk,Fibre,Packing,Plank,Signal,Spar,Spindle,Survey,Throat,Verdigris}.uasset
    Meshes/SM_{OfferPass,RideBerth,RideSill,LegacyVolume,EmptyLectern,NFInlay,NFCollection}.uasset
    Materials/M_TidalRock.uasset
    Sound/{ChDeparture,ChAboard,ChHaul,ChRooms,ChAbsence,ChPatrol,ChDawn,ChSight,ChExamine,ChDeduce,CabinCrossing,CabinReturn,BreakOnStone,GlassFocus,GlassRelease,CardTurn,LockedSpindle,WindowSleeve,DistantSquall,Newsprint,VaultLatch,WharfBell}.uasset
    Recall/folio{0{0..9},{10..38}}.voice
    Recall/crossing{0{0..9},{10..63}}.voice
    Meshes/SM_{PacketShip,PacketCabinCut,PacketRails,PacketGlass,HeritageHull,Shipwright,PacketFlag,CrossingSea,ChannelSky,CoalSteam,BowMist,Strays,OctagonCut,VestibuleFinish,LanternGallery,LanternCrown,WelcomeHost,Porcelain,KeeperPort,PortReef,ChannelReef,BrassOptic,SteamerLid,SteamerTrunk,IronWalk}.uasset
    Materials/M_{Brine,HeritageMetal,DawnSky,CoalSteam,BowMist,DeckSpray,Fore_Flank}.uasset
    Fittings/T_{BreakCloud,BreakLight,Spindrift,Soundings}.uasset
    Fittings/{M_H35_{Hall,Ship,Scope,Case},T_Pack_{Hall,Ship,Scope,Case}_{Base,Normal,ORM}}.uasset
    Hydrography/T_HY_{Soundings,Pier}_{C,N}.uasset
    Letterpress/T_LP_Late_{C,N}.uasset
    PacketLiner/T_LN_{Bronze,Lacquer,Timber}_{Finish,Normal}.uasset
    LanternGallery/M_LG_{Walnut,Brass,Spine,Calf,Runner,Amber}.uasset
    Actors/SK_{OfferHost,OfferTower,OfferPalm,RailGuest,HelmMaster}.uasset
    Meshes/SM_{LinerSalon,LinerHatch,LateGazette,HydroChart,PierList,PLWheel,FolioGoods,Dispatch,PacketScope,PacketLid,OfferMark,OfferSmoke,OilskinSet}.uasset
    Meshes/SM_CJ{GateL,GateR,LeverL,LeverR,Surround,Hall,Floor,Gallery,Reveals,Leaf,Grip,Sash}.uasset
    Meshes/SM_CRStudy{1..4}.uasset
    Materials/Invitation/M_DS_{Deckle,Reverse,Manuscript,Oxblood}.uasset
    Sound/{UnderDeck,ByRail,PortSteps,FobUp,FobDown,PassToken,Graphite,Sleeve,Escapement}.uasset
    Recall/chrono-{pocket,dial,hour,minute,seconds}.png
    Recall/frontispiece.type
)
for item in "${files[@]}";do
    [[ -s "$asset/$item" ]] && [[ "$(stat -f %z "$asset/$item")" -gt 1000 ]] || fail "游戏资源缺失或不完整 ${item}，请下载整个仓库。"
done
# PCM16 mono 24 kHz. Each 60 Hz lip sample uses four channels plus two closing frames.
for stem in mouth{35..37} crossing{07,16,17,19,20,22,23,34,36,38,41,48,51,56,60,61};do
    file="$asset/Recall/$stem.keys"
    voice="$asset/Recall/$stem.voice"
    if [[ "$stem" == mouth* ]];then voice="$asset/Recall/folio${stem#mouth}.voice";fi
    [[ -s "$file" ]] || fail "对白口型缺失 $stem，请下载整个仓库。"
    samples=$(stat -f %z "$voice")
    [[ "$(stat -f %z "$file")" -eq $(( ((samples-44)/800+2)*4 )) ]] || fail "口型与录音时长不符 $stem，请同步下载音频和口型。"
done
echo 'UE 5.9、Xcode、Metal 与主要关卡资源已找到。'
if [[ "${1:-}" == --check ]];then exit 0;fi
if [[ "${1:-}" != --build-only ]];then /bin/bash Unreal/one_player.sh;fi
echo '正在编译原生游戏模块。首次启动还需编译着色器，请保留本窗口。'
"$builder" RainMuseumEditor Mac Development -Project="$project" -architecture=arm64 -MaxParallelActions="${RAIN_JOBS:-2}" -WaitMutex -NoHotReloadFromIDE
if [[ "${1:-}" == --build-only ]];then exit 0;fi
/bin/bash Unreal/one_player.sh
exec "$editor" "$project" /Game/Archive/Maps/EastIsland -game -NoSplash -NoLiveCoding -NoP4 -NoAnalytics -Windowed -ResX=1600 -ResY=900 "$@"
