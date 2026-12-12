#!/usr/bin/env bash
set -euo pipefail

mkdir -p \
  "${SIMBOX_HOME}" \
  "${XDG_DATA_HOME}" \
  "${XDG_CONFIG_HOME}" \
  "${XDG_CACHE_HOME}"

if [[ -n "${SIMBOX_AUTO_BOOT_DEVICE:-}" ]]; then
  simbox native boot "${SIMBOX_AUTO_BOOT_DEVICE}" || true
fi

# simbox turbo serve start 默认带 --bg，容器主进程需直接前台运行 serve
exec "${SIMBOX_X86SIM_BIN}" serve --listen "0.0.0.0:${SIMBOX_PORT:-8080}"
