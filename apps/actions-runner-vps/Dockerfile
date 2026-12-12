ARG RUNNER_VERSION

FROM ghcr.io/actions/actions-runner:${RUNNER_VERSION} AS runner
FROM ghcr.io/astral-sh/uv:0.13.15@sha256:9e1afff0fa28872489c48436636abdb8b81f1a7cb4ad2052e73cb28b834f0027 AS uv
FROM docker.io/oven/bun:1.4.5@sha256:3aa040e5445efa09d75bb428a64ba50db13e2b3ac9b6b0c7f145615f62b2ee18 AS bun
FROM docker.io/mikefarah/yq:4.54.3@sha256:7834187596ad56fd5a81436114e0b0b9dd54c91bb43946d1f7145b2be5f9c3d2 AS yq
FROM ghcr.io/jdx/mise:2026.12.7@sha256:c3f74f2603aebb39f07537398680b099767730ee9cac702948c47a11aeaeeaa0 AS mise

FROM mcr.microsoft.com/dotnet/runtime-deps:10.0.16-noble@sha256:b1a0b1e8116082810ca5962a25a5fbbbc5c1254562305454f6747122dbf25545

ARG NIX_VERSION

ENV DEBIAN_FRONTEND=noninteractive \
    RUNNER_MANUALLY_TRAP_SIG=1 \
    ACTIONS_RUNNER_PRINT_LOG_TO_STDOUT=1 \
    ImageOS=ubuntu24

# 显式声明 libatomic1：actions/runner 中 Node 25+ 二进制运行时需要 libatomic.so.1
RUN apt-get -qq update \
  && apt-get -qq install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    curl \
    git \
    jq \
    libatomic1 \
    pkg-config \
    python3 \
    python3-venv \
    unzip \
    wget \
    xz-utils \
    zstd \
  && install -d -m 0755 /etc/apt/keyrings \
  && curl -fsSL https://cli.github.com/packages/githubcli-archive-keyring.gpg \
    -o /etc/apt/keyrings/githubcli-archive-keyring.gpg \
  && chmod go+r /etc/apt/keyrings/githubcli-archive-keyring.gpg \
  && echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/githubcli-archive-keyring.gpg] https://cli.github.com/packages stable main" \
    > /etc/apt/sources.list.d/github-cli.list \
  && apt-get -qq update \
  && apt-get -qq install -y --no-install-recommends gh \
  && rm -rf /var/lib/apt/lists/* /tmp/* /var/tmp/* \
  && groupadd --gid 1001 runner \
  && useradd --uid 1001 --gid 1001 --create-home --shell /bin/bash runner \
  && install -d -m 0755 -o runner -g runner /nix \
  && install -d -m 0755 /etc/nix \
  && printf '%s\n' \
    'experimental-features = nix-command flakes' \
    'sandbox = false' \
    'filter-syscalls = false' \
    'build-users-group =' \
    > /etc/nix/nix.conf

WORKDIR /home/runner
COPY --from=runner --chown=1001:1001 /home/runner /home/runner

USER runner

ENV USER=runner \
    NIX_PROFILES="/nix/var/nix/profiles/default /home/runner/.nix-profile" \
    NIX_SSL_CERT_FILE="/etc/ssl/certs/ca-certificates.crt" \
    PATH="/home/runner/.nix-profile/bin:/nix/var/nix/profiles/default/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"

RUN curl -fsSL "https://releases.nixos.org/nix/nix-${NIX_VERSION:?}/install" | sh -s -- --no-daemon --no-modify-profile --no-channel-add \
  && nix-collect-garbage -d \
  && rm -rf /home/runner/.cache/* \
  && nix --version \
  && nix eval --expr '1 + 1'

COPY --from=uv /uv /uvx /usr/local/bin/
COPY --from=bun /usr/local/bin/bun /usr/local/bin/bunx /usr/local/bin/
COPY --from=yq /usr/bin/yq /usr/local/bin/yq
COPY --from=mise /usr/local/bin/mise /usr/local/bin/mise

RUN ./config.sh --version \
  && git --version \
  && gh --version \
  && jq --version \
  && yq --version \
  && python3 --version \
  && uv --version \
  && bun --version \
  && mise --version \
  && rm -rf /home/runner/.cache/*
