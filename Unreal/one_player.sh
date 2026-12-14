#!/bin/bash
# Check before starting another renderer. Never signal or take focus from a running game.
set -eu
user=$(/usr/bin/id -u)
pattern='^(.*/)?RainMuseum(-Mac-Shipping)?( |$)|^.*/UnrealEditor( |$).*RainMuseum[.]uproject .*[-]game( |$)'
status=0
/usr/bin/pgrep -u "$user" -f "$pattern" >/dev/null || status=$?
case "$status" in
    0) echo '巨人馆已在运行。请切回原来的窗口，或退出后再启动。没有打开第二个游戏。' >&2;exit 1 ;;
    1) exit 0 ;;
    *) echo '无法确认游戏是否已启动。请检查当前窗口后再试。' >&2;exit 2 ;;
esac
