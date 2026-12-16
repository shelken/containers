#!/usr/bin/env bash
set -euo pipefail

IMAGE="${1:?usage: $0 <image>}"

# certmode=manual + IP hostname 走自签证书；关闭 STUN 与 80 端口，最小化端口占用
cid="$(docker run -d --rm -p 127.0.0.1:18066:8666 \
  -e DERP_DOMAIN=127.0.0.1 \
  -e DERP_CERT_MODE=manual \
  -e DERP_ADDR=:8666 \
  -e DERP_STUN=false \
  -e DERP_HTTP_PORT=-1 \
  "${IMAGE}")"
cleanup() {
  docker rm -f "${cid}" >/dev/null 2>&1 || true
}
trap cleanup EXIT

ready=0
for _ in $(seq 1 30); do
  if ! docker inspect -f '{{.State.Running}}' "${cid}" 2>/dev/null | grep -qx true; then
    echo "container exited early:" >&2
    docker logs "${cid}" >&2 || true
    exit 1
  fi
  if curl -fsS --max-time 2 -k https://127.0.0.1:18066/derp/probe >/dev/null 2>&1; then
    ready=1
    break
  fi
  sleep 1
done

if [ "${ready}" -ne 1 ]; then
  echo "timed out waiting for derper probe:" >&2
  docker logs "${cid}" >&2 || true
  exit 1
fi

code="$(curl -fsS --max-time 2 -k -o /dev/null -w '%{http_code}' https://127.0.0.1:18066/generate_204)"
if [ "${code}" != "204" ]; then
  echo "generate_204 returned ${code}" >&2
  docker logs "${cid}" >&2 || true
  exit 1
fi

docker stop -t 5 "${cid}" >/dev/null
