#!/usr/bin/env bash
set -euo pipefail

mkdir -p \
  "${SIMBOX_HOME}" \
  "${XDG_DATA_HOME}" \
  "${XDG_CONFIG_HOME}" \
  "${XDG_CACHE_HOME}" \
  "${XDG_STATE_HOME}"

# 在可写 tmpfs（如 /dev/shm）下创建当前用户私有的运行目录，并清理异常退出可能残留的状态文件
install -d -m 0700 "${XDG_RUNTIME_DIR}"
rm -f "${XDG_RUNTIME_DIR}/x86sim-serve.json"

# simbox turbo serve start 默认带 --bg，容器主进程需直接前台运行 serve
exec "${SIMBOX_X86SIM_BIN}" serve --listen "0.0.0.0:${SIMBOX_PORT:-8080}" "$@"
