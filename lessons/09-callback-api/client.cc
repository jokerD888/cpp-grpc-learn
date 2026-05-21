// === Lesson 09：Callback 客户端（unary 用 std::future 包装最方便） ===

#include <future>
#include <iostream>
#include <memory>

#include <grpcpp/grpcpp.h>
#include "echo.pb.h"
#include "echo.grpc.pb.h"

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = cbk::Echo::NewStub(ch);

    // ── unary：用 callback API 把 RPC 包成 future，调用方爽 ──
    grpc::ClientContext ctx;
    cbk::Req req; req.set_text("hello");
    cbk::Rep reply;

    std::promise<grpc::Status> pr;
    auto fut = pr.get_future();
    // async() 是 callback API 提供的便捷接口，参数最后一项是 lambda（status）→ void
    stub->async()->Say(&ctx, &req, &reply, [&pr](grpc::Status s) {
        pr.set_value(std::move(s));
    });
    auto status = fut.get();
    if (status.ok()) std::cout << "[unary] " << reply.text() << "\n";
    else std::cout << "[unary] err: " << status.error_message() << "\n";

    // bidi 客户端 reactor 比较长，留作课后练习——可参考 grpc 官方 examples/cpp/keyvaluestore
}
