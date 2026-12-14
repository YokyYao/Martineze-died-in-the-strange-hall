#!/bin/bash
# Optional. No user credentials, global package changes or cloud generation.
set -euo pipefail
cd "$(dirname "$0")"
export LC_ALL=en_US.UTF-8
case "${1:-}" in
    ""|--check|--compat) ;;
    *) echo "用法：bash 安装本地对话.command [--check | --compat]" >&2;exit 2 ;;
esac
py=agent/.venv/bin/python
if [[ "${1:-}" == --check && ! -x "$py" ]];then
    echo '本地 AI 尚未安装。可先直接试玩，或运行 bash 安装本地对话.command。' >&2
    exit 1
fi
if [[ ! -x "$py" ]];then
    if ! command -v python3.11 >/dev/null;then
        echo '请先安装 arm64 版 Python 3.11，然后再运行本文件。普通试玩可以直接打开「试玩巨人馆.command」。' >&2
        exit 1
    fi
    python3.11 -m venv agent/.venv
fi
"$py" -c 'import platform,sys;assert platform.machine()=="arm64" and sys.version_info[:2]==(3,11),"请使用 arm64 版 Python 3.11"'
if [[ "${1:-}" == --check ]];then exec "$py" agent/setup_models.py --check;fi
echo '正在安装项目内的 Python 依赖和可选模型。仅模型约 5.71 GB。中断后可以再次运行。'
"$py" -m pip install --disable-pip-version-check -r agent/requirements.txt
"$py" agent/setup_models.py
if [[ "${1:-}" == --compat ]];then "$py" agent/build_runtime.py;fi
