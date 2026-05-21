# Lesson 03 · Unary RPC 完整往返

把第 01 课的"能跑"升级成"扛住三种结局"：成功、业务错、超时。

## 跑法

```bash
./scripts/lesson.sh 03
```

预期：

```
[ok]       10/3 = 3 r=1
[biz-err]  ERR code=3 msg="divisor must not be 0"
[deadline] ERR code=4 msg="Deadline Exceeded"
```

## 关键状态码

| 数值 | 名字 | 啥时候返 |
|------|------|----------|
| 0  | OK | 一切正常 |
| 3  | INVALID_ARGUMENT | 客户端传错了（除零、参数缺失） |
| 4  | DEADLINE_EXCEEDED | 客户端 set_deadline 到了 server 还没回 |
| 1  | CANCELLED | 客户端主动取消（断线/Ctrl-C） |
| 14 | UNAVAILABLE | server 没起 / 不可达 |

完整列表见 `grpc::StatusCode`。

## 这一课的核心是

`ServerContext` 和 `ClientContext` 是 RPC 的"侧带"通道。RPC 真正的输入输出在 `request` / `reply` 里走，但 deadline、cancel、metadata（第 06 课）这些**带外信息**全在 context 上。

## 自检练习

把 server 端 `IsCancelled()` 那段去掉。客户端跑 `[deadline]` 那一项时，server 会不会少做点什么？想清楚为什么"早点检查"对节约 server 资源至关重要。
