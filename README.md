

一个用于构建和管理Docker容器镜像的项目，包含多个应用容器。

## 应用列表

| 应用名称                 | 描述                                                   | 架构支持                 | 来源                                                        |
| ------------------------ | ------------------------------------------------------ | ------------------------ | ----------------------------------------------------------- |
| actions-runner-vps       | 预装常用开发工具与单用户 Nix 的 GitHub Actions Runner  | linux/amd64, linux/arm64 | [actions/runner](https://github.com/actions/runner)         |
| alertmanager-wechatrobot | Alertmanager 告警转发到企业微信机器人的 Webhook 服务   | linux/amd64, linux/arm64 | 自制                                                        |
| caddy                    | 基于 Caddy 构建的 Web 服务器，包含 Cloudflare DNS 插件 | linux/amd64, linux/arm64 | [caddyserver/caddy](https://github.com/caddyserver/caddy)   |
| derper                   | Tailscale 自建 DERP 中继服务器                          | linux/amd64, linux/arm64 | [tailscale/tailscale](https://github.com/tailscale/tailscale) |
| simple-hello-world       | 基于 Nginx 的静态示例页面服务                          | linux/amd64, linux/arm64 | 自制                                                        |
| zte-mifi-exporter        | ZTE 便携式 WiFi 设备的 Prometheus 导出器（例如 ZTE F50） | linux/amd64, linux/arm64 | 自制                                                        |



## 许可证

本项目采用MIT许可证。具体应用的许可证请参考各自的源码仓库。
