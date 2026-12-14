#!/bin/bash
# Explicit, local QA of the staged build inside its own app sandbox.
set -euo pipefail
cd "$(dirname "$0")/.."
archive="${RAIN_ARCHIVE:-$PWD/tmp/ue/Packaged}"
app="$archive/Mac/RainMuseum.app"
player="$app/Contents/MacOS/RainMuseum-Mac-Shipping"
saved="$HOME/Library/Containers/local.sevalin.rainmuseum/Data/Library/Application Support/Epic/RainMuseum/Saved"
proof="${RAIN_PROOF:-$PWD/tmp/ue/playerproof}"
mkdir -p "$proof"
test -x "$player"
/usr/bin/codesign --verify --deep --strict "$app"
if [[ "$#" == 0 ]];then set -- 131 151 121 101 97 96 95 94 93 92 91 90 89;fi
for view in "$@";do
    case "$view" in
    131) a=131;b=148 ;;
    151) a=151;b=156 ;;
    157) a=157;b=168 ;;
    169) a=169;b=174 ;;
    175) a=175;b=186 ;;
    187) a=187;b=201 ;;
    202) a=202;b=215 ;;
    121) a=121;b=126 ;;
    101) a=101;b=118 ;;
    97) a=1;b=27 ;;
    96) a=28;b=34 ;;
    95) a=35;b=39 ;;
    94) a=40;b=48 ;;
    93) a=49;b=58 ;;
    92) a=59;b=65 ;;
    91) a=66;b=75 ;;
    90) a=76;b=83 ;;
    89) a=84;b=88 ;;
    17|100) a="$view";b="$view";;
    *) exit 2 ;;
    esac
    /bin/bash Unreal/one_player.sh
    stamp="$proof/launch-$view"
    touch "$stamp"
    opt=""
    if [[ "$view" == 17 || "$view" == 100 ]];then opt=-RainLocalAI;fi
    "$player" -RainVerify -RainInspect="$view" $opt -RenderOffscreen -ResX=1920 -ResY=1080 -Windowed -unattended -NoSplash -NoP4 -NoAnalytics -NoCrashDialog -UTF8Output -stdout -FullStdOutLogOutput -AudioMixerNull > "$proof/player-$view.log" 2>&1
    record="$saved/RainQA/Check-$view.txt"
    [[ -s "$record" && "$record" -nt "$stamp" ]] || { echo "No new result for $view";exit 3; }
    cp -p "$record" "$proof/"
    for ((i=a;i<=b;i++));do
        path="$saved/Screenshots/$(printf 'UE_%02d.png' "$i")"
        [[ -s "$path" && "$path" -nt "$stamp" ]] || { echo "No new image $i";exit 4; }
        cp -p "$path" "$proof/"
    done
    cat "$record";echo
done
