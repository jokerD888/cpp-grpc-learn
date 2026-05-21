# Lesson 01 · Hello gRPC

跑通第一个 unary RPC：客户端发 `SayHello("gRPC")`，服务端回 `"Hello, gRPC!"`。

## 跑法

容器里：

```bash
./scripts/lesson.sh 01
```

预期输出：

```
Server listening on 0.0.0.0:50051
Server says: Hello, gRPC!
```

## 这一课的 4 件事

1. **`.proto` → C++**：`hello.proto` 经 protoc 生成 `hello.pb.{h,cc}` 与 `hello.grpc.pb.{h,cc}`，前者是 message，后者是 service stub。
2. **服务端三段式**：继承 `Service` 基类 → `ServerBuilder` 装配 → `BuildAndStart` + `Wait`。
3. **客户端三段式**：`CreateChannel` → `NewStub` → 同步调用 + 检查 `Status`。
4. **同步 API 的代价**：每个进来的 RPC 占一个线程。能用，但不抗高并发，留给第 08/09 课。

## 自检练习

把 `req.set_name("gRPC")` 注释掉再编。运行后 server 的回包是什么？想想为什么——这就是 proto3 默认值的设计：缺省字段读到的是零值（空字符串），不能区分"没传"和"传了空串"。

## 关键文件

| 文件 | 作用 |
|------|------|
| `hello.proto` | 接口定义；这是契约 |
| `server.cc` | 服务实现 + 启动 |
| `client.cc` | 调用方 |
| `CMakeLists.txt` | 用 `grpc_generate_cpp` 宏，2 行串起来 |
