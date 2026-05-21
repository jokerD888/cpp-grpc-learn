# C++ gRPC 从 0 学习

按阶段学 gRPC + C++20，每课一个独立可运行的 server + client。

技术栈：gRPC v1.66 / C++20 / CMake + Ninja / Docker（容器内开发，宿主只装 IDE）。

## 第一次启动

```bash
# 1. 构建镜像（第一次约 25–40 分钟，编译 grpc 全家桶）
docker compose build

# 2. 进入开发容器
docker compose run --rm dev

# 容器里：跑第 01 课
./scripts/lesson.sh 01
```

后续每次：`docker compose run --rm dev` 直接进容器。

## 学习路线

### 基础篇 · 跑通第一个 RPC

| 课 | 主题 | 目录 |
|----|------|------|
| 01 | Hello gRPC：环境与第一个 unary | `lessons/01-hello-grpc/` |
| 02 | Protobuf 基础：message / enum / 嵌套 | `lessons/02-protobuf-basics/` |
| 03 | Unary RPC 完整往返（Status / deadline） | `lessons/03-unary-rpc/` |
| 04 | Server Streaming | `lessons/04-server-streaming/` |
| 05 | Client Streaming & Bidi Streaming | `lessons/05-client-bidi-streaming/` |

### 进阶篇 · 异步与拦截

| 课 | 主题 | 目录 |
|----|------|------|
| 06 | Metadata 与 Deadline 传播 | `lessons/06-metadata-deadline/` |
| 07 | Status / Error Model（rich error） | `lessons/07-error-model/` |
| 08 | Async API：CompletionQueue + tag 状态机 | `lessons/08-async-cq/` |
| 09 | Callback API（Reactor，新写法） | `lessons/09-callback-api/` |
| 10 | Interceptor：客户端 + 服务端 | `lessons/10-interceptor/` |

### 高级篇 · 生产化

| 课 | 主题 | 目录 |
|----|------|------|
| 11 | TLS + mTLS | `lessons/11-tls-mtls/` |
| 12 | Health Check + Reflection | `lessons/12-health-reflection/` |
| 13 | Keepalive / Retry / 负载均衡 | `lessons/13-keepalive-retry-lb/` |
| 14 | 实战：Chat 服务（bidi + auth + TLS） | `lessons/14-chat-app/` |

## 仓库结构

```
cpp-grpc-learn/
├── Dockerfile / docker-compose.yml   # 开发容器
├── CMakeLists.txt                    # 顶层，自动收录 lessons/*
├── cmake/grpc_helpers.cmake          # 共享：.proto 生成宏
├── proto/                            # 本课用到的 .proto（部分课就近放在 lesson 目录）
├── lessons/NN-xxx/                   # 每课：CMakeLists + server.cc + client.cc + README
└── scripts/
    ├── lesson.sh NN                  # 编译并跑第 NN 课
    └── build.sh                      # 全量编译
```

## 风格约定

- 每课文件头部固定三段：**概念点 ≤3 行 → 代码（逐行注释解释"为什么"）→ 一个最小练习**。
- 注释解释设计动机（为什么这样写），而非翻译代码（这行做了什么）。
- 不留 TODO；当课没讲透的概念就别引入。
