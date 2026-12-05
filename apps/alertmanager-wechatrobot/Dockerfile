# Build stage
ARG GO_VERSION=1.25.5

FROM golang:${GO_VERSION}-alpine AS builder

WORKDIR /app

COPY main.go go.mod ./

RUN go build -o alertmanager-wechatrobot main.go

# Final stage
FROM alpine:3.25.0@sha256:69447917796609cfd4bc55d0e4989e311549510ca3c5ee4eb768e25dce5f78bc

WORKDIR /app

# Install ca-certificates for HTTPS and tzdata for timezone support
RUN apk add --no-cache ca-certificates tzdata

COPY --from=builder /app/alertmanager-wechatrobot .

# Create non-root user
RUN addgroup -g 1000 -S robot &&     adduser -u 1000 -S robot -G robot

USER robot

EXPOSE 8080

ENTRYPOINT ["./alertmanager-wechatrobot"]
