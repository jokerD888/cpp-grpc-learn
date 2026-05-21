# Lesson 13 · Keepalive / Retry / 负载均衡

把生产里最常微调的三组 channel 参数过一遍。

## 跑法

```bash
./scripts/lesson.sh 13
```

预期：5 行 `ping #X -> OK`。如果**没**开 retry，会看到 OK/FAIL 交替（server 设计成奇数次 fail）。

## 三组配置

### 1. Keepalive（防中间设备掐 TCP）

| 参数 | 含义 | 推荐值 |
|------|------|--------|
| GRPC_ARG_KEEPALIVE_TIME_MS | 多久没流量就发 PING | 30s（频繁会被 LB 拉黑） |
| GRPC_ARG_KEEPALIVE_TIMEOUT_MS | PING 多久没回就判死 | 10s |
| GRPC_ARG_KEEPALIVE_PERMIT_WITHOUT_CALLS | 没活跃 RPC 也发 PING | 1（开） |

注意：server 端会限制 client 太频繁 PING，太频繁会被回 GOAWAY。

### 2. Retry（service config JSON）

```json
{
  "methodConfig": [{
    "name": [{"service": "lb.Svc"}],
    "retryPolicy": {
      "maxAttempts": 4,
      "initialBackoff": "0.1s",
      "maxBackoff": "1s",
      "backoffMultiplier": 2.0,
      "retryableStatusCodes": ["UNAVAILABLE"]
    }
  }]
}
```

**只重试幂等失败**：UNAVAILABLE / DEADLINE_EXCEEDED 一般可重试；ALREADY_EXISTS / FAILED_PRECONDITION 千万别重试。

### 3. Load Balancing

```json
"loadBalancingConfig": [{"round_robin":{}}]
```

要让 LB 真正生效，target 必须能解析出**多个**地址。两种姿势：

- DNS 多 A 记录：`dns:///myservice.default.svc.cluster.local`
- xDS（Envoy/Istio 配套）：`xds:///myservice`

本课只是单 server 演示，配了 round_robin 也没多个后端可均衡——重点理解 JSON 格式。

## 自检练习

把客户端 service config 里的 `retryPolicy` 整段删掉再跑，应该看到 5 个 ping 里 OK/FAIL 交替。这就是默认无 retry 的行为。

## 常见踩坑

1. **service config JSON 拼错** → grpc 静默 fallback 到默认。打开日志 `GRPC_VERBOSITY=debug GRPC_TRACE=service_config`。
2. **maxAttempts 包含首次** → maxAttempts=4 = 1 次原始 + 3 次重试，不是 4 次重试。
3. **method name 大小写** → service 名要跟 .proto 里的 `package.Service` 完全一致。
