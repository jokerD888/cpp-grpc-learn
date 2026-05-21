// === Lesson 08：Async 客户端 —— 一次发 N 个 RPC，统一在 CQ 上等结果 ===
// 同步客户端发 N 个 RPC 必须串行；async 客户端能 fire 多个，谁先回收谁的。

#include <iostream>
#include <memory>

#include <grpcpp/grpcpp.h>
#include "echo.pb.h"
#include "echo.grpc.pb.h"

struct AsyncCall {
    echox::Rep reply;
    grpc::ClientContext ctx;
    grpc::Status status;
    // ResponseReader：异步 unary 的客户端句柄；Finish 通知它把结果丢回 CQ
    std::unique_ptr<grpc::ClientAsyncResponseReader<echox::Rep>> reader;
    std::string label;
};

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = echox::Echo::NewStub(ch);
    grpc::CompletionQueue cq;

    // 同时发 3 个 RPC
    for (int i = 0; i < 3; ++i) {
        auto* call = new AsyncCall;
        call->label = "n=" + std::to_string(i);
        echox::Req req; req.set_text(call->label);

        // 1. AsyncSay 立刻返回 reader，不阻塞
        call->reader = stub->AsyncSay(&call->ctx, req, &cq);
        // 2. Finish 把 reply/status/tag 注册：完成时 cq 会把 tag 弹出来
        call->reader->Finish(&call->reply, &call->status, /*tag=*/call);
    }

    // 主循环：等 3 个事件
    int got = 0;
    void* tag;
    bool ok;
    while (got < 3 && cq.Next(&tag, &ok)) {
        auto* call = static_cast<AsyncCall*>(tag);
        if (ok && call->status.ok()) {
            std::cout << "[" << call->label << "] -> " << call->reply.text() << "\n";
        } else {
            std::cout << "[" << call->label << "] failed\n";
        }
        delete call;
        ++got;
    }
    cq.Shutdown();
}
