# Lesson 04 · Server Streaming

服务端推流：客户端一次请求，服务端连续返回多条消息。常见场景：行情推送、日志 tail、进度回调。

## 跑法

```bash
./scripts/lesson.sh 04
```

预期：每 300ms 收到一条，共 3 条。

## 与 unary 的差异（核心 4 行）

|  | unary | server streaming |
|--|-------|------------------|
| .proto | `returns (X)` | `returns (stream X)` |
| server 签名 | `Status f(ctx, req, X*)` | `Status f(ctx, req, ServerWriter<X>*)` |
| client 调用 | `stub->f(ctx, req, &rep)` | `stub->f(ctx, req)` 返回 `Reader` |
| 收尾 | 看 `Status` | 循环 `Read` 后 `Finish()` 拿 Status |

## 三件容易踩坑的事

1. **Read 返回 false 不一定是错** —— 也可能是流正常结束。要靠 Finish 的 Status 判定。
2. **Write 返回 false** —— 对端断开，立刻 break，别白干。
3. **必须 Finish** —— 即使 Read 走完了，不调 Finish 会泄漏 ClientReader 内部资源。

## 自检练习

把 client 端的 `while (reader->Read(&e))` 在第 1 条后 `break;`，**不调 Finish**。再跑一次，看 server 端能不能感知到？日志会不会触发 IsCancelled？想清楚为什么"显式 Finish"不是仪式而是必要。
