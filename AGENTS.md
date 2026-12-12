## 项目原则

- 使用 `Conventional Commits` 规范：`<type>[optional scope]: <description>`，提交信息应分点简洁，**标题英文，内容中文**

## 做什么

- 主要用于构建镜像/容器化服务
- 通过统一的CI/CD流程打包服务镜像 `.github/workflows/release.yml`
- `apps` 下包含了简单的容器化操作例如`apps/caddy`,用一个Dockerfile构建外部任意服务; 也有形如`apps/zte-mifi-exporter`这种简单的自维护服务

## 不做什么

- 过于复杂的服务不该在这个仓库

## 版本约定

- 基础镜像版本来自 `docker-bake.hcl` 的变量，注解用 `datasource=docker`，值与 Docker 标签一致（不带 `v`）
- 所有版本号只从 `docker-bake.hcl` 引入，Dockerfile 仅通过无默认值的 `ARG` 接收（不依赖 `DOCKER_META_VERSION`：PR 构建时它是 `sandbox`）；禁止在 Dockerfile 中为 bake 传入的版本 `ARG` 写默认值，避免双份版本号漂移与 Renovate 冲突，忽略 BuildKit 的 `InvalidDefaultArgInFrom` 警告
- Dockerfile 里写死的镜像引用（`FROM`、`# syntax=`）写到 patch 版本并钉 digest（`镜像:1.2.3-alpine@sha256:...`），禁止 `latest` 与 `1-alpine` 这类浮动 tag：浮动 tag 的补丁更新不会生成写明版本号的 Renovate PR，构建出的镜像也看不出基底版本；经 bake 变量传入的版本同样写到 patch

## 架构约定

- 所有镜像的 `docker-bake.hcl`（`target "image-all"`）必须至少同时构建 `linux/amd64` 与 `linux/arm64` 两个架构，禁止单架构镜像：保证统一 Release Attest 与每日 Vulnerability Scan 链路可用，并支持跨架构复用
