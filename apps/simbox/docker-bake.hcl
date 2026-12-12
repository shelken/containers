target "docker-metadata-action" {}

variable "APP" {
  default = "simbox"
}

variable "VERSION" {
  // renovate: datasource=github-releases depName=anshpay/simbox
  default = "0.1.1"
}

variable "X86SIM_VERSION" {
  // renovate: datasource=github-releases depName=x86sim/x86sim
  default = "0.13.0"
}

variable "SOURCE" {
  default = "https://github.com/anshpay/simbox"
}

group "default" {
  targets = ["image-local"]
}

target "image" {
  inherits = ["docker-metadata-action"]
  # x86sim 仅提供 linux/amd64 二进制，本地与发布构建统一约束平台
  platforms = [
    "linux/amd64"
  ]
  args = {
    VERSION        = "${VERSION}"
    X86SIM_VERSION = "${X86SIM_VERSION}"
  }
  labels = {
    "org.opencontainers.image.source" = "${SOURCE}"
  }
}

target "image-local" {
  inherits = ["image"]
  output   = ["type=docker"]
  tags     = ["${APP}:${VERSION}"]
}

target "image-all" {
  inherits = ["image"]
}
