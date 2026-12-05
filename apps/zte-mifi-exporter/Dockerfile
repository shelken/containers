# Build stage
ARG GO_VERSION=1.23.5

FROM golang:${GO_VERSION}-alpine AS builder

WORKDIR /app

COPY go.mod ./
COPY main.go ./
COPY internal/ ./internal/

RUN go build -o zte-mifi-exporter .

# Final stage
FROM alpine:3.25.0@sha256:69447917796609cfd4bc55d0e4989e311549510ca3c5ee4eb768e25dce5f78bc

WORKDIR /app

# Install ca-certificates for HTTPS and tzdata for timezone
RUN apk add --no-cache ca-certificates tzdata

COPY --from=builder /app/zte-mifi-exporter .

# Create non-root user
RUN addgroup -g 1000 -S exporter && \
    adduser -u 1000 -S exporter -G exporter

USER exporter

EXPOSE 9586

ENTRYPOINT ["./zte-mifi-exporter"]
