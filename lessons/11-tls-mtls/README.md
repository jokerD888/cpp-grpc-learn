# Lesson 11 · TLS + mTLS

把 RPC 套上 TLS。本课用自签 CA 演示 mTLS（双向证书校验），关掉客户端证书要求即变单向 TLS。

## 跑前准备

```bash
# 在容器里
cd lessons/11-tls-mtls
chmod +x gen-certs.sh
./gen-certs.sh
cd ../..
./scripts/lesson.sh 11
```

预期：`secret: hello demo-client`（CN 来自 client.crt 的 subject）。

## 三个 credential 类型

| 类型 | 谁用 | 干啥 |
|------|------|------|
| `SslServerCredentials(opts)` | server | 提供 server.{key,crt}；mTLS 时还要 ca.crt 验客户端 |
| `SslCredentials(opts)` | client | 提供 ca.crt 验 server；mTLS 时还要 client.{key,crt} |
| `InsecureXxxCredentials()` | 学习/内网 | 明文 TCP，生产禁用 |

## 三种 client_certificate_request 模式

| 常量 | 含义 |
|------|------|
| DONT_REQUEST_CLIENT_CERTIFICATE | 不要客户端证书（单向 TLS） |
| REQUEST_CLIENT_CERTIFICATE_BUT_DONT_VERIFY | 要但不校验（测试用） |
| REQUEST_AND_REQUIRE_CLIENT_CERTIFICATE_AND_VERIFY | 必须有且必须验（mTLS 标准模式，本课用这个） |

## 5 个最常见踩坑

1. **target 与 SAN 不匹配** → `error:0A000086:SSL routines::certificate verify failed`。新版 OpenSSL 已不再用 CN，只看 SAN。
2. **证书过期** → 同样的 verify failed。`openssl x509 -in xxx.crt -noout -dates` 自查。
3. **CA 链不全** → server 中间证书漏给，导致客户端拿不到完整链。
4. **key 与 crt 不匹配** → server 直接起不来。`openssl x509 -modulus` vs `openssl rsa -modulus` 对一下。
5. **mTLS 时忘了在 server 端塞 root CA** → 收到 client cert 但没 CA 验，握手失败。

## 自检练习

把 server 端 `client_certificate_request` 改成 `DONT_REQUEST_CLIENT_CERTIFICATE`，client 端注释掉 `pem_private_key/pem_cert_chain` 两行。仍然能跑通——这是单向 TLS，只验 server。理解了这个，你就懂为啥 HTTPS 网站绝大多数是单向 TLS。
