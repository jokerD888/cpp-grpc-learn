# Lesson 08 · Async API（CompletionQueue）

异步 API 是 grpc 老牌高性能写法。难点不在 API 本身，在**理解 tag-driven 状态机**。

## 跑法

```bash
./scripts/lesson.sh 08
```

预期：3 行 `[n=X] -> async-echo: n=X`，顺序可能乱（异步嘛）。

## CQ 模型一图流

```
┌──────────────┐        RPC 进来        ┌──────────────┐
│ AsyncService │ ─── PROCESS tag ───→  │  CQ::Next     │
│  RequestSay  │                        │  循环主线程    │
└──────────────┘                        └──────┬───────┘
       ↑                                        │
       │  spawn 下一个 CallData                 │
       │  上一个走 PROCESS→FINISH               │
       └────────────────────────────────────────┘
```

## tag 状态机的核心 3 件事

1. **CREATE**：构造时调 `RequestSay(...)` 把自己挂到 cq 上，等下一个真正的 RPC 进来。
2. **PROCESS**：cq 弹出我了，说明 RPC 已收到。**第一件事是 spawn 下一个 CallData**，否则 server 没下一个空 slot 就接不了客。然后处理业务，调 `responder_.Finish` 异步写回。
3. **FINISH**：写完。`delete this`，让生命周期结束。

## 同步 vs 异步 vs Callback（第 09 课）

| 维度 | 同步 | Async CQ | Callback |
|------|------|----------|----------|
| 心智成本 | 最低 | 最高（写状态机） | 中（写 reactor） |
| 性能 | 一线程一 RPC | 一线程 N RPC | 一线程 N RPC |
| 易出 bug | 少 | 多（tag 用错就 UAF） | 中 |
| 推荐 | 学习/低 QPS | 老代码维护 | 新代码首选 |

新项目优先 Callback。学 CQ 是为了看懂老代码、为了知道底层。

## 自检练习

把 `new CallData(service_, cq_);` 那行删掉。重启 server 后，client 还能成功几次？想清楚为啥"不 spawn 下一个就只能接一次"。
