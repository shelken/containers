target "docker-metadata-action" {}

variable "APP" {
  default = "derper"
}

variable "VERSION" {
  // renovate: datasource=github-releases depName=tailscale/tailscale
  default = "1.106.6"
}

variable "GO_VERSION" {
  // renovate: datasource=docker depName=golang
  default = "1.27.5"
}

variable "SOURCE" {
  default = "https://github.com/tailscale/tailscale"
}

group "default" {
  targets = ["image-local"]
}

target "image" {
  inherits = ["docker-metadata-action"]
  args = {
    VERSION = "${VERSION}"
    GO_VERSION = "${GO_VERSION}"
  }
  labels = {
    "org.opencontainers.image.source" = "${SOURCE}"
  }
}

target "image-local" {
  inherits = ["image"]
  output = ["type=docker"]
  tags = ["${APP}:${VERSION}"]
}

target "image-all" {
  inherits = ["image"]
  platforms = [
    "linux/amd64",
    "linux/arm64"
  ]
}
