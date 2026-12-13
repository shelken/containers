#!/usr/bin/env bash
set -euo pipefail

IMAGE="${1:?usage: $0 <image>}"

# 1. 验证非 root 下 simbox CLI、x86sim 路径发现以及必需 CLI 与共享库完整度
docker run --rm --entrypoint bash "${IMAGE}" -lc '
  set -eux
  export XDG_DATA_HOME=/tmp/x86sim-check/data \
         XDG_CACHE_HOME=/tmp/x86sim-check/cache \
         XDG_RUNTIME_DIR=/tmp/x86sim-check/run
  mkdir -p "${XDG_DATA_HOME}" "${XDG_CACHE_HOME}"
  install -d -m 0700 "${XDG_RUNTIME_DIR}"
  simbox --help >/dev/null
  python3 -c '\''from simbox.paths import find_x86sim_binary; p = find_x86sim_binary(); assert p is not None, "x86sim not found"'\''
  "${SIMBOX_X86SIM_BIN}" x86sim --help >/dev/null
  "${SIMBOX_X86SIM_BIN}" aot setup check --json > /tmp/x86sim-check/check.json || true
  python3 -c '\''import json; data = json.load(open("/tmp/x86sim-check/check.json")); checks = {c["name"]: c for c in data.get("checks", [])}; print(json.dumps(checks, indent=2)); assert checks.get("Programs", {}).get("level") == "ok", checks.get("Programs"); assert "Shared libraries" not in checks, checks.get("Shared libraries")'\''
  for lib in libvulkan.so.1 libGLdispatch.so.0 libEGL.so.1 libGLX.so.0 libXext.so.6; do
    /sbin/ldconfig -p | grep -Fq "${lib}"
  done
  vulkaninfo --summary | grep -Fq "VK_LAYER_SHELKEN_hide_quad_control"
'

# 2. 验证 entrypoint 会剥离 LaunchDaemons 目录与 plist 的组可写权限，随后监听 8080 并支持 SIGTERM 优雅退出
cid="$(docker run -d --rm -p 127.0.0.1:18080:8080 --entrypoint bash "${IMAGE}" -lc '
  mkdir -p /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons
  touch /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons/test.plist
  chmod 0775 /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons
  chmod 0664 /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons/test.plist
  exec /usr/bin/tini -- /usr/local/bin/entrypoint.sh
')"
cleanup() {
  docker rm -f "${cid}" >/dev/null 2>&1 || true
}
trap cleanup EXIT

ready=0
for _ in $(seq 1 60); do
  if ! docker inspect -f '{{.State.Running}}' "${cid}" 2>/dev/null | grep -qx true; then
    echo "container exited early:" >&2
    docker logs "${cid}" >&2 || true
    exit 1
  fi
  if (echo >/dev/tcp/127.0.0.1/18080) 2>/dev/null; then
    ready=1
    break
  fi
  sleep 1
done

if [ "${ready}" -ne 1 ]; then
  echo "timed out waiting for simbox port 8080:" >&2
  docker logs "${cid}" >&2 || true
  exit 1
fi

dir_mode="$(docker exec "${cid}" stat -c '%a' /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons)"
plist_mode="$(docker exec "${cid}" stat -c '%a' /data/simbox/xdg/data/x86sim/var/device-a64-test/LaunchDaemons/test.plist)"
if [ "${dir_mode}" != "755" ] || [ "${plist_mode}" != "644" ]; then
  echo "expected LaunchDaemons modes 755/644 after entrypoint, got ${dir_mode}/${plist_mode}" >&2
  exit 1
fi

docker stop -t 10 "${cid}" >/dev/null
