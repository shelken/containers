# x86sim v0.13.0 要求 glibc 2.38/2.39+，需使用 Debian 13 (trixie)
FROM python:3.12.16-slim-trixie@sha256:5b5fe805d367f8f5a359ded6ab2652b7f9a206453ee6ee789c0045ba6ec15016

ARG VERSION
ARG X86SIM_VERSION

RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates \
      curl \
      iproute2 \
      libvulkan1 \
      mesa-vulkan-drivers \
      openssl \
      tini \
      vulkan-tools \
    && rm -rf /var/lib/apt/lists/*

# 安装上游发布 wheel 并校验 SHA256SUMS.txt
RUN set -eux; \
    ver="${VERSION#v}"; \
    whl="simbox-${ver}-py3-none-any.whl"; \
    base="https://github.com/anshpay/simbox/releases/download/v${ver}"; \
    mkdir -p /tmp/simbox-dl; \
    curl -fsSL "${base}/${whl}" -o "/tmp/simbox-dl/${whl}"; \
    curl -fsSL "${base}/SHA256SUMS.txt" -o /tmp/simbox-dl/SHA256SUMS.txt; \
    (cd /tmp/simbox-dl && sha256sum -c --ignore-missing SHA256SUMS.txt); \
    pip install --no-cache-dir --no-deps "/tmp/simbox-dl/${whl}"; \
    rm -rf /tmp/simbox-dl

# 预解压 AppImage，免除容器运行时 /dev/fuse 依赖
RUN set -eux; \
    ver="${X86SIM_VERSION#v}"; \
    file="x86sim-${ver}-x86_64.AppImage"; \
    base="https://github.com/x86sim/x86sim/releases/download/v${ver}"; \
    mkdir -p /opt/x86sim /tmp/x86sim-dl; \
    curl -fsSL "${base}/${file}" -o "/tmp/x86sim-dl/${file}"; \
    curl -fsSL "${base}/SHA256SUMS" -o /tmp/x86sim-dl/SHA256SUMS; \
    (cd /tmp/x86sim-dl && sha256sum -c --ignore-missing SHA256SUMS); \
    chmod +x "/tmp/x86sim-dl/${file}"; \
    (cd /opt/x86sim && "/tmp/x86sim-dl/${file}" --appimage-extract >/dev/null); \
    rm -rf /tmp/x86sim-dl

# 构建期实测真实启动器加载、必需 CLI 与共享库完整度（使用临时目录避免重复 payload 落入镜像层）
RUN set -eux; \
    export XDG_DATA_HOME=/tmp/x86sim-check/data \
           XDG_CACHE_HOME=/tmp/x86sim-check/cache \
           XDG_RUNTIME_DIR=/tmp/x86sim-check/run \
           X86SIM_DARLING_MODE=nonroot; \
    mkdir -p "${XDG_DATA_HOME}" "${XDG_CACHE_HOME}" "${XDG_RUNTIME_DIR}"; \
    /opt/x86sim/squashfs-root/AppRun x86sim --help >/dev/null; \
    /opt/x86sim/squashfs-root/AppRun aot setup check --json > /tmp/x86sim-check/check.json || true; \
    python3 -c 'import json, sys; data = json.load(open("/tmp/x86sim-check/check.json")); checks = {c["name"]: c for c in data.get("checks", [])}; print(json.dumps(checks, indent=2)); assert checks.get("Programs", {}).get("level") == "ok", checks.get("Programs"); assert "Shared libraries" not in checks, checks.get("Shared libraries")'; \
    rm -rf /tmp/x86sim-check

RUN groupadd --gid 1000 simbox && \
    useradd --uid 1000 --gid 1000 --home-dir /data/simbox --shell /bin/bash simbox && \
    install -d -m 0755 -o 1000 -g 1000 /data/simbox && \
    install -d -m 0700 -o 1000 -g 1000 /run/x86sim

COPY entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod +x /usr/local/bin/entrypoint.sh

ENV HOME=/data/simbox \
    SIMBOX_HOME=/data/simbox \
    SIMBOX_X86SIM_BIN=/opt/x86sim/squashfs-root/AppRun \
    XDG_DATA_HOME=/data/simbox/xdg/data \
    XDG_CONFIG_HOME=/data/simbox/xdg/config \
    XDG_CACHE_HOME=/data/simbox/xdg/cache \
    XDG_STATE_HOME=/data/simbox/xdg/state \
    XDG_RUNTIME_DIR=/run/x86sim \
    X86SIM_DARLING_MODE=nonroot

USER 1000:1000
WORKDIR /data/simbox

EXPOSE 8080

ENTRYPOINT ["/usr/bin/tini", "--", "/usr/local/bin/entrypoint.sh"]
