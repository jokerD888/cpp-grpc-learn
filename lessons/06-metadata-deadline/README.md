# Lesson 06 · Metadata + Deadline

把 RPC 的"侧带"数据看清楚：身份、超时、trace id 都在这里走。

## 跑法

```bash
./scripts/lesson.sh 06
```

预期：

```
[Bearer secret] user=u-42 role=admin region=cn-east-1 reqid=req-abc
[Bearer wrong] err: code=7 msg=bad token
```

## Metadata 三件事

| 类别 | 何时发 | 典型用途 |
|------|--------|----------|
| Client metadata | RPC 开始时随 HTTP/2 header 发出 | 鉴权 token、tenant id、trace |
| Initial metadata（server→client） | server 第一次写 reply 之前 | 服务端版本、分片信息 |
| Trailing metadata（server→client） | RPC 结束时随 HTTP/2 trailer 发 | request id、用量计费 |

## 命名硬性规则

- key 必须**全小写**；大写字符 grpc 会拒。
- value 必须 **ASCII**；要传二进制，key 必须以 **`-bin`** 结尾，value base64 编码（grpc 自动做）。

## Deadline 是会传播的

客户端 `set_deadline(now+2s)`，server 端 `ctx->deadline()` 拿到的就是同一时间点。如果这个 server 又往下游发 RPC，应该把 deadline **往下传**——下游不知道你还剩多久就可能比你晚返回，那你这层也只能 DEADLINE_EXCEEDED。

## 自检练习

把 client 端 `set_deadline` 改成 `now + 100ms`，并在 server 端 `Whoami` 里加 `std::this_thread::sleep_for(200ms)`。看是不是收到 `code=4 DEADLINE_EXCEEDED`。这就是为啥 server 业务循环里要 `IsCancelled()`。
