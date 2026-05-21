# Lesson 10 · Interceptor

拦截器 = grpc 的中间件。**业务代码零改动**，全局加日志、tracing、鉴权、限流。

> ⚠️ 当前的 C++ Interceptor API 在 `grpc::experimental::` 命名空间下——名字虽然写着 experimental，但已稳定多年，生产里大量在用。

## 跑法

```bash
./scripts/lesson.sh 10
```

预期：

```
[client] ping #0 ok
[itc] -> /itc.Svc/Ping
[itc] <- /itc.Svc/Ping took 320us
... (×3)
```

## Hook 点速查

| Hook | 含义 |
|------|------|
| PRE_SEND_INITIAL_METADATA | 客户端：metadata 出门前。改 header 的最佳时机 |
| PRE_SEND_MESSAGE | 客户端/服务端：消息序列化前。可改 message |
| POST_RECV_MESSAGE | 收到消息已反序列化。可看 message |
| POST_SEND_STATUS | 服务端：RPC 即将完成。统计耗时的固定时机 |
| PRE_RECV_INITIAL_METADATA | 服务端：刚收到客户端 header。鉴权的固定时机 |

完整列表见 `grpc::experimental::InterceptionHookPoints` 枚举。

## 三条铁律

1. **必须 `m->Proceed()`**——不调 RPC 卡死。
2. 拦截器是**每 RPC 一个实例**（工厂模式），所以可以安全存 RPC 级状态（如 start_time）。
3. 注入的 metadata 要满足 grpc 命名规则（小写、二进制要 `-bin`）。

## 自检练习

把 server 端拦截器的 `m->Proceed()` 注释掉，再跑 client。3 个 ping 会怎么样？想清楚 Proceed 在 grpc 流水线里的角色。
