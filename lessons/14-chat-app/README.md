# Lesson 14 · 实战 ChatRoom

把前 13 课综合起来做一个最小可用聊天后端：**bidi streaming + token 鉴权 + 广播**。

## 跑法

`lesson.sh` 是"起 server + 跑 client"的一次性脚本，不适合多客户端聊天。手动开三个 shell：

```bash
# Shell A：起 server
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug   # 第一次
cmake --build build --target 14-chat-app_server 14-chat-app_client
./build/lessons/14-chat-app/14-chat-app_server

# Shell B：进同一容器另开 shell
docker compose exec dev bash
./build/lessons/14-chat-app/14-chat-app_client alice

# Shell C：再开一个
docker compose exec dev bash
./build/lessons/14-chat-app/14-chat-app_client bob
```

在 alice 输入一行回车，bob 那边能看到。`/quit` 或 Ctrl-D 退出。

## 这一课覆盖的前面知识点

| 知识点 | 来自 | 在哪用 |
|--------|------|--------|
| bidi streaming | 04/05 | proto 的 `stream … returns stream …` |
| Callback Reactor | 09 | server 端 `ChatReactor` 继承 `ServerBidiReactor` |
| Metadata 鉴权 | 06 | `ctx->client_metadata()` 读 authorization |
| Status 错误码 | 03/07 | `UNAUTHENTICATED` 拒绝无 token 的连接 |
| 多线程并发 | 05 | client 用读线程 + 主写线程，server 用 mutex 保护 outbox |

## 留给你的扩展（不必完成，但理解透）

1. **TLS 化**（第 11 课）：把 `InsecureXxx` 换成 `SslXxx`，多客户端同时连。
2. **健康检查**（第 12 课）：在 server `main` 加 `EnableDefaultHealthCheckService(true)`，K8s 就能探活。
3. **Interceptor 替换 token 校验**（第 10 课）：把鉴权从 reactor 构造函数挪到 server interceptor，业务代码就纯净了。
4. **持久化历史**：新人加入时推送最近 50 条历史。
5. **room id**：从 metadata 读 `x-room-id`，按房间分桶广播。

## 一个生产级聊天还差什么

| 功能 | 思路 |
|------|------|
| 鉴权 token 过期/刷新 | metadata 拦截器 + JWT 校验 |
| 限流 | server interceptor，按 user/IP token bucket |
| 多副本 | Redis pubsub 跨实例广播；按 room hash sticky 路由 |
| 离线消息 | message broker（kafka/pulsar）持久化 |
| 端到端加密 | 应用层 nacl/age 而非 TLS（TLS 只解决传输层） |

每一项都能再展开一个 14 课。

## 自检练习

把 server 的 token 校验那段挪进 OnReadDone（在 `if (!ok)` 之后再判 metadata）。再跑一次。会出问题——想清楚为什么"鉴权必须在第一次 Read 之前"。
