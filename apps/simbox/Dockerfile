FROM python:3.12.16-slim-bookworm@sha256:44cf1793efa7c7a476bb0f2cff81443f4a072c90c1cb127e2924933daa3e8c64

ARG VERSION
ARG X86SIM_VERSION

RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates \
      curl \
      git \
      libfuse2 \
      libglib2.0-0 \
      libpixman-1-0 \
      libvulkan1 \
      mesa-vulkan-drivers \
      squashfuse \
      tini \
      vulkan-tools \
    && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir \
      "git+https://github.com/anshpay/simbox.git@v${VERSION#v}"

# 预解压 AppImage，避免容器运行时强依赖 /dev/fuse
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
    test -x /opt/x86sim/squashfs-root/AppRun; \
    rm -rf /tmp/x86sim-dl

COPY entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod +x /usr/local/bin/entrypoint.sh

ENV HOME=/data/simbox \
    SIMBOX_HOME=/data/simbox \
    SIMBOX_X86SIM_BIN=/opt/x86sim/squashfs-root/AppRun \
    XDG_DATA_HOME=/data/simbox/xdg/data \
    XDG_CONFIG_HOME=/data/simbox/xdg/config \
    XDG_CACHE_HOME=/data/simbox/xdg/cache \
    APPIMAGE_EXTRACT_AND_RUN=1

WORKDIR /data/simbox

EXPOSE 8080

ENTRYPOINT ["/usr/bin/tini", "--", "/usr/local/bin/entrypoint.sh"]
