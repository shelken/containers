target "docker-metadata-action" {}

variable "APP" {
  default = "actions-runner-vps"
}

variable "VERSION" {
  default = "0.1.0"
}

variable "RUNNER_VERSION" {
  // renovate: datasource=docker depName=ghcr.io/actions/actions-runner
  default = "2.339.0"
}

variable "NIX_VERSION" {
  // renovate: datasource=github-tags depName=NixOS/nix
  default = "2.36.0"
}

variable "SOURCE" {
  default = "https://github.com/actions/runner"
}

group "default" {
  targets = ["image-local"]
}

target "image" {
  inherits = ["docker-metadata-action"]
  args = {
    RUNNER_VERSION = "${RUNNER_VERSION}"
    NIX_VERSION = "${NIX_VERSION}"
  }
  labels = {
    "org.opencontainers.image.source" = "${SOURCE}"
    "io.shelken.runner.version"       = "${RUNNER_VERSION}"
    "io.shelken.nix.version"          = "${NIX_VERSION}"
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
