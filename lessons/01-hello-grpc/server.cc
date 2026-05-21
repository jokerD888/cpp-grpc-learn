// === Lesson 01：Hello gRPC（服务端） ===
// 目标：起一个 gRPC server，监听 0.0.0.0:50051，回应 SayHello。

// ── 概念点 ──
// 1. Service impl = 继承 protoc 生成的 <Service>::Service 基类，重写每个 rpc 方法。
// 2. ServerBuilder 是搭 server 的"链式装配器"：加端口 → 注册 service → BuildAndStart。
// 3. 同步 API 下，每个进来的 RPC 占用一个线程；并发量大时要切到 async 或 callback API（08/09 课）。

#include <iostream>
#include <memory>
#include <string>

#include <grpcpp/grpcpp.h>
// 这两个头由 protoc 生成（路径来自 cmake helper 的 GEN_DIR）
#include "hello.pb.h"
#include "hello.grpc.pb.h"

// 为啥继承 Greeter::Service 而不是 Greeter？
// 因为 Greeter 是 namespace 占位（含 NewStub 客户端工厂），Service 才是服务端基类。
// 这是 protoc-gen-grpc 的固定约定。
class GreeterServiceImpl final : public hello::Greeter::Service {
    // 同步方法签名固定：返回 grpc::Status，三个参数（context, request, response）
    // ServerContext：本次 RPC 的元数据 + 取消信号 + 客户端 metadata，第 06 课会展开
    grpc::Status SayHello(grpc::ServerContext* /*context*/,
                          const hello::HelloRequest* request,
                          hello::HelloReply* reply) override {
        // 拼回包：注意 reply 是 protoc 给我们传进来的空 message，直接 set_<field>
        reply->set_message("Hello, " + request->name() + "!");
        // OK 即成功；后面课会演示返回 grpc::Status(StatusCode::INVALID_ARGUMENT, "msg")
        return grpc::Status::OK;
    }
};

int main() {
    // 0.0.0.0 而不是 127.0.0.1：容器内必须监听全部网卡，否则 docker -p 端口映射进不来
    const std::string address = "0.0.0.0:50051";
    GreeterServiceImpl service;

    grpc::ServerBuilder builder;
    // InsecureServerCredentials = 明文 TCP，本课先跑通；TLS 留到第 11 课
    builder.AddListeningPort(address, grpc::InsecureServerCredentials());
    // 把 service 注册进来。一个 server 可以挂多个 service
    builder.RegisterService(&service);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    std::cout << "Server listening on " << address << std::endl;
    // Wait() 阻塞主线程，直到 Shutdown() 被调用（Ctrl-C → SIGINT 默认会让进程退出）
    server->Wait();
    return 0;
}
