#!/usr/bin/env bash
set -euo pipefail

umask 0022

mkdir -p \
  "${SIMBOX_HOME}" \
  "${XDG_DATA_HOME}" \
  "${XDG_CONFIG_HOME}" \
  "${XDG_CACHE_HOME}" \
  "${XDG_STATE_HOME}"

# K8s fsGroup 会将 PVC 目录/文件设为组可写，而 Darling launchctl 拒载组可写的 LaunchDaemons plist
for d in \
  "${XDG_DATA_HOME}"/x86sim/app/*/darling/libexec/darling/System/Library/LaunchDaemons \
  "${XDG_DATA_HOME}"/x86sim/app/*/darling/libexec/darling/Library/LaunchDaemons \
  "${XDG_DATA_HOME}"/x86sim/var/*/LaunchDaemons; do
  if [ -d "${d}" ]; then
    chmod -R go-w "${d}"
  fi
done

# 在可写 tmpfs（如 /dev/shm）下创建当前用户私有的运行目录，并清理异常退出可能残留的状态文件
install -d -m 0700 "${XDG_RUNTIME_DIR}"
rm -f "${XDG_RUNTIME_DIR}/x86sim-serve.json"

# simbox turbo serve start 默认带 --bg，容器主进程需直接前台运行 serve
exec "${SIMBOX_X86SIM_BIN}" serve --listen "0.0.0.0:${SIMBOX_PORT:-8080}" "$@"
