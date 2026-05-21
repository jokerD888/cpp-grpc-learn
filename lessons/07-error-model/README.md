# Lesson 07 · Error Model（rich error）

`StatusCode + 文本` 不够时，怎么把"哪些字段错了"这种结构化信息传给客户端。

## 跑法

```bash
./scripts/lesson.sh 07
```

预期：

```
[ok] ok: ord-BOOK-1-2
[double-bad] code=3 msg=bad request, see details
  - sku: must not be empty
  - qty: must be > 0
```

## 工业界标准做法

业界惯例是 `google.rpc.Status` 协议（带 `code/message/details` 的标准结构）。本课为了**不引入 googleapis 依赖**，用一个自定义 `BadRequest` 演示了同样的思路：

1. server 把错误细节 message 序列化成 bytes
2. 塞进 `grpc::Status(code, msg, bytes)` 的第三个参数
3. 客户端 `status.error_details()` 拿 bytes，自己 ParseFromString

跨语言对接 Google API 时（如 Vertex AI / Cloud），就把 BadRequest 换成 `google.rpc.BadRequest` / `ResourceInfo` / `RetryInfo`，效果完全一致。

## Status 三段式记忆法

| 段 | 含义 | 谁能看 |
|----|------|--------|
| code | 程序判分支用 | 客户端 |
| message | 给人看的，可放报错日志 | 客户端 + 日志 |
| details | 结构化的，给程序自动处理用 | 客户端解码 |

不要把结构化数据塞进 message 字符串拼接——客户端解析正则比 protobuf 慢且脆。

## 自检练习

把 server 端 `details.violations_size() > 0` 改成永远 false。再跑一次 `[double-bad]`，能不能拿到 `code=0` 而 `order_id` 为空的响应？想清楚为啥**永远要先判 status.ok()**——非 OK 时 reply 内容未定义。
