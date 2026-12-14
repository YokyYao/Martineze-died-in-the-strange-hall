#!/bin/zsh
# Keep the local character actor alive just for the duration of this game.
set -eu
cd -- "$(dirname "$0")" || exit 1
app="$PWD/巨人馆·Unreal.app"
python="$PWD/agent/.venv/bin/python"
if [[ ! -x "$app/Contents/MacOS/RainMuseum" && ! -x "$app/Contents/MacOS/RainMuseum-Mac-Shipping" ]]; then
    echo '请把本文件和「巨人馆·Unreal.app」放在同一个游戏文件夹内。'
    exit 1
fi
function local_lover_online() {
  /usr/bin/curl --noproxy '*' -fsS --max-time 2 http://127.0.0.1:8917/status 2>/dev/null |
    /usr/bin/grep -q '"scene": "archive"'
}
if local_lover_online; then
  /usr/bin/open "$app"
  exit 0
fi
if [[ ! -x "$python" ]]; then
    echo '没有找到本机模型环境。游戏仍可使用录好的对话和离线举证。'
    /usr/bin/open "$app"
    exit 0
fi
echo '正在启动本机恋人对话与主持人。请保留本窗口，退出游戏后服务会自动关闭。'
"$python" -u agent/service.py --island &
actor=$!
function close_my_actor() {
    if kill -0 "$actor" 2>/dev/null; then kill -TERM "$actor" 2>/dev/null || true; fi
}
trap close_my_actor EXIT
trap 'exit 0' INT TERM HUP
for attempt in {1..90}; do
  if local_lover_online; then break; fi
  if ! kill -0 "$actor" 2>/dev/null; then break; fi
  /bin/sleep .2
done
if ! local_lover_online; then echo '模型暂不可用。本次仍可使用录好的问答和离线举证。'; fi
/usr/bin/open -W "$app"
