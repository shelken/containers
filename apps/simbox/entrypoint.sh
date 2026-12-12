#!/usr/bin/env bash
set -euo pipefail

mkdir -p \
  "${SIMBOX_HOME}" \
  "${XDG_DATA_HOME}" \
  "${XDG_CONFIG_HOME}" \
  "${XDG_CACHE_HOME}" \
  "${XDG_STATE_HOME}"

# x86sim serve 将状态与访问令牌写入 $XDG_RUNTIME_DIR/x86sim-serve.json，且不会自建父目录
install -d -m 0700 "${XDG_RUNTIME_DIR}"

# simbox turbo serve start 默认带 --bg，容器主进程需直接前台运行 serve
exec "${SIMBOX_X86SIM_BIN}" serve --listen "0.0.0.0:${SIMBOX_PORT:-8080}"
