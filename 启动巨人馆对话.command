#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
/bin/bash Unreal/one_player.sh
for game in '巨人馆·Unreal 0.11.app' '巨人馆·Unreal.app' 'tmp/ue/Packaged/Mac/RainMuseum.app';do
    if [[ -x "$game/Contents/MacOS/RainMuseum-Mac-Shipping" ]];then
        exec /usr/bin/open "$game" --args -RainLocalAI
    fi
done
exec /bin/bash 试玩巨人馆.command -RainLocalAI
