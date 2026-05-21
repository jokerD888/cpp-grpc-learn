# Lesson 12 · Health Check + Reflection

让 K8s 探活 + grpcurl 调试无需带 .proto。

## 跑法

```bash
# 终端 A：起 server
./scripts/lesson.sh 12

# 终端 B：进同一个容器另开 shell（docker compose exec dev bash），跑工具
grpc_health_probe -addr=localhost:50051                    # → status: SERVING
grpc_health_probe -addr=localhost:50051 -service=biz.Biz   # → status: SERVING
grpcurl -plaintext localhost:50051 list
grpcurl -plaintext localhost:50051 biz.Biz/Hello
```

## Health Service 的两层

| 层 | key | 用途 |
|----|-----|------|
| 整体 | 空字符串 `""` | "整个进程是否健康"。grpc 默认会维护 |
| 单服务 | `"biz.Biz"` | 多服务挂同一进程时按 service 区分 |

K8s liveness/readiness 探针用 `grpc_health_probe -addr=... -service=...` 即可。

## Reflection 是怎么生效的

Reflection 是一个标准 grpc service（`grpc.reflection.v1alpha.ServerReflection`），客户端调它的 `ServerReflectionInfo`，server 把所有已注册服务的 FileDescriptorProto 推回去。grpcurl 拿到后即可在本地构造 message。

**生产环境是否开 reflection？** 内部网/测试环境强烈建议开（debug 利器）；公网暴露的服务要权衡——它泄露了完整接口结构。

## 链接 grpc++_reflection

```cmake
target_link_libraries(... PRIVATE gRPC::grpc++_reflection)
```

Health 是 grpc++ 自带，不用额外链。

## 自检练习

把 `health->SetServingStatus("biz.Biz", true);` 改成 `false`，再跑 `grpc_health_probe -service=biz.Biz`，看返回的 status 是什么。这就是滚动发布时"优雅下线"的钩子位置。
