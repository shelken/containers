# x86sim v0.13+ 要求 glibc 2.38/2.39+，需使用 Debian 13 (trixie)
FROM python:3.15.3-slim-trixie@sha256:b70a7fb3e60ceaf202ec9643be7d05cfddd334840ec58c54cda64242d743e41d AS vk-layer-builder

# 编译极简 Vulkan 隐式层，修正 Pascal 等旧驱动暴露 VK_KHR_shader_quad_control 却缺少 VK_KHR_shader_maximal_reconvergence 导致的管线校验失败
RUN apt-get update && apt-get install -y --no-install-recommends \
      gcc \
      libc6-dev \
      libvulkan-dev \
    && rm -rf /var/lib/apt/lists/*

COPY vk_hide_quad_control.c /build/vk_hide_quad_control.c
RUN gcc -O2 -shared -fPIC -fvisibility=hidden -Wall -Wextra \
      -o /build/libvk_hide_quad_control.so /build/vk_hide_quad_control.c -lpthread

FROM python:3.15.3-slim-trixie@sha256:b70a7fb3e60ceaf202ec9643be7d05cfddd334840ec58c54cda64242d743e41d

ARG SIMBOX_VERSION
ARG X86SIM_VERSION

# 除 Vulkan/Mesa（AMD/Intel/CPU）外，一并提供 GLVND 调度层作为闭源驱动（如 NVIDIA CDI）的标准用户态 ABI
RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates \
      curl \
      iproute2 \
      libegl1 \
      libglvnd0 \
      libglx0 \
      libvulkan1 \
      mesa-vulkan-drivers \
      openssl \
      tini \
      vulkan-tools \
    && rm -rf /var/lib/apt/lists/*

# 安装上游发布 wheel 并校验 SHA256SUMS.txt
RUN set -eux; \
    ver="${SIMBOX_VERSION#v}"; \
    whl="simbox-${ver}-py3-none-any.whl"; \
    base="https://github.com/anshpay/simbox/releases/download/v${ver}"; \
    mkdir -p /tmp/simbox-dl; \
    curl -fsSL "${base}/${whl}" -o "/tmp/simbox-dl/${whl}"; \
    curl -fsSL "${base}/SHA256SUMS.txt" -o /tmp/simbox-dl/SHA256SUMS.txt; \
    (cd /tmp/simbox-dl && sha256sum -c --ignore-missing SHA256SUMS.txt); \
    pip install --no-cache-dir --no-deps "/tmp/simbox-dl/${whl}"; \
    rm -rf /tmp/simbox-dl

# 预解压 AppImage 并放开只读/遍历权限，确保非 root 用户可读可执行且不可写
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
    chmod -R a+rX,go-w,u-s,g-s /opt/x86sim/squashfs-root; \
    rm -rf /tmp/x86sim-dl

RUN groupadd --gid 1000 simbox && \
    useradd --uid 1000 --gid 1000 --home-dir /data/simbox --shell /bin/bash simbox && \
    install -d -m 0755 -o 1000 -g 1000 /data/simbox

COPY --from=vk-layer-builder /build/libvk_hide_quad_control.so /usr/local/lib/libvk_hide_quad_control.so
COPY vk_hide_quad_control.json /usr/share/vulkan/implicit_layer.d/vk_hide_quad_control.json
COPY entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod 0755 /usr/local/lib/libvk_hide_quad_control.so /usr/local/bin/entrypoint.sh && \
    chmod 0644 /usr/share/vulkan/implicit_layer.d/vk_hide_quad_control.json

ENV HOME=/data/simbox \
    SIMBOX_HOME=/data/simbox \
    SIMBOX_X86SIM_BIN=/opt/x86sim/squashfs-root/AppRun \
    XDG_DATA_HOME=/data/simbox/xdg/data \
    XDG_CONFIG_HOME=/data/simbox/xdg/config \
    XDG_CACHE_HOME=/data/simbox/xdg/cache \
    XDG_STATE_HOME=/data/simbox/xdg/state \
    XDG_RUNTIME_DIR=/dev/shm/x86sim \
    X86SIM_DARLING_MODE=nonroot

USER 1000:1000
WORKDIR /data/simbox

EXPOSE 8080

ENTRYPOINT ["/usr/bin/tini", "--", "/usr/local/bin/entrypoint.sh"]
