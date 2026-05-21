// === Lesson 01：Hello gRPC（客户端） ===
// 目标：连上 50051，发一次 SayHello，打印返回。

// ── 概念点 ──
// 1. Channel = 一条到 server 的逻辑连接（懒建立 TCP，复用 HTTP/2 多路复用）。
// 2. Stub = 在 channel 上调具体 service 方法的代理对象，由 NewStub 工厂创建。
// 3. ClientContext 必须每次 RPC 新建一份；它存 deadline / metadata / 取消标志，不能跨 RPC 复用。

#include <iostream>
#include <memory>
#include <string>

#include <grpcpp/grpcpp.h>
#include "hello.pb.h"
#include "hello.grpc.pb.h"

int main(int argc, char** argv) {
    // 容器内：server 与 client 同进程或同 compose 网络时，target 用 "localhost:50051"
    // 由 lesson.sh 在同一进程内 fork 出 server，所以这里就是 localhost
    const std::string target = "localhost:50051";

    // CreateChannel 立即返回，不会等 TCP 握手；首次 RPC 才真正连
    auto channel = grpc::CreateChannel(target, grpc::InsecureChannelCredentials());

    // Stub 由 hello::Greeter::NewStub 生成——这是 protoc 在 .grpc.pb.h 里给我们的工厂
    std::unique_ptr<hello::Greeter::Stub> stub = hello::Greeter::NewStub(channel);

    // 准备请求
    hello::HelloRequest req;
    req.set_name("gRPC");

    hello::HelloReply reply;
    grpc::ClientContext ctx;  // 一次 RPC 一份，函数返回后自动析构

    // 同步调用：阻塞直到拿到 Status。为啥参数列表是 (ctx, req, &reply)？
    // 这是 protoc-gen-grpc 同步 stub 的固定形态：context+req 输入，reply 输出
    grpc::Status status = stub->SayHello(&ctx, req, &reply);

    if (!status.ok()) {
        // 非 OK 时 reply 内容未定义，必须先看 status
        std::cerr << "RPC failed: " << status.error_code()
                  << " " << status.error_message() << std::endl;
        return 1;
    }

    std::cout << "Server says: " << reply.message() << std::endl;
    return 0;
}
