# Lesson 09 · Callback API（推荐的新写法）

跟第 08 课同样的 echo，看代码量减半、心智成本砍光。

## 跑法

```bash
./scripts/lesson.sh 09
```

预期：`[unary] cb-echo: hello`。

## 与 Async CQ 的对照

| 任务 | Async CQ | Callback |
|------|----------|----------|
| 接 unary | 写 CallData 状态机（CREATE/PROCESS/FINISH）+ 主循环 cq.Next | 重写 `Say()`，调 `reactor->Finish` |
| spawn 下一个连接 | 业务里手动 `new CallData()` | grpc 内部线程池自动接客 |
| bidi | 自己管两个 stream + tag | 继承 ServerBidiReactor，重写 OnReadDone/OnWriteDone |
| 客户端发 N 个 RPC | 自己维护 cq.Next 循环 | `stub->async()->Say(..., [](Status){})` 一行 |

## 三个 Reactor 钩子

| 钩子 | 啥时候触发 | 干啥 |
|------|------------|------|
| OnReadDone(ok) | StartRead 完成 | ok=false 是流结束，调 Finish；否则处理 + StartWrite |
| OnWriteDone(ok) | StartWrite 完成 | 接着 StartRead 下一条 |
| OnDone() | RPC 整个结束（成功/失败/cancel 都会调） | `delete this` |

## 啥时候还用 CQ？

- 维护老代码
- 需要把 grpc 嵌到自己的事件循环里（callback 默认起内部线程池）

新项目无脑选 callback。

## 自检练习

把 `OnReadDone` 里 `if (!ok)` 那段改成永远 `Finish(OK)`，server 只回一次就关闭。client 那个 reactor（你自己加）能不能感知？想清楚 OnReadDone 的 ok=false 在 grpc 里的语义——它是**收完最后一条**和**对端断开**的统一信号。
