#!/usr/bin/env bash
# 生成 mTLS 演示证书：self-signed CA + server cert + client cert
# 用法：在容器内 cd lessons/11-tls-mtls && ./gen-certs.sh
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p certs
cd certs

# 1. 自签 CA
openssl genrsa -out ca.key 2048
openssl req -x509 -new -key ca.key -days 365 -out ca.crt \
    -subj "/CN=Demo CA" >/dev/null 2>&1

# 2. server 证书。CN=localhost 是关键——客户端要校验 SAN/CN
openssl genrsa -out server.key 2048
openssl req -new -key server.key -out server.csr \
    -subj "/CN=localhost" >/dev/null 2>&1
# SAN 现代客户端必须有；只写 CN 会被新版 OpenSSL 拒
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
    -out server.crt -days 365 \
    -extfile <(printf "subjectAltName=DNS:localhost,IP:127.0.0.1") >/dev/null 2>&1

# 3. client 证书（mTLS 用）
openssl genrsa -out client.key 2048
openssl req -new -key client.key -out client.csr \
    -subj "/CN=demo-client" >/dev/null 2>&1
openssl x509 -req -in client.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
    -out client.crt -days 365 >/dev/null 2>&1

echo "✓ certs generated under $(pwd)"
ls
