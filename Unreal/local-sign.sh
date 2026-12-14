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
if [[ "${RAIN_ACTOR:-auto}" != 0 ]];then
  if [[ -x agent/.venv/bin/python && -s agent/weights/model.safetensors && -s agent/voices/Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit/model.safetensors && -s agent/voices/kokoro-v1.0.onnx && -s agent/voices/voices-v1.0.bin ]];then
    agent/.venv/bin/python Unreal/embed_actor.py "$app/Contents/Resources/EastActor"
  elif [[ "${RAIN_ACTOR:-auto}" == 1 ]];then
    echo '本地模型不完整，无法生成带 AI 的版本。' >&2
    exit 3
  else
    echo '未配置可选模型，继续打包带预录对白的基础关卡。'
  fi
fi
/usr/bin/codesign --force --sign - --timestamp=none --entitlements "$settings/RainClient.entitlements" "$app"
/usr/bin/codesign --verify --strict --deep "$app"
printf '本地试玩签名已核验 · %s\n' "$version"

