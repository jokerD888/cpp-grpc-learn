// === Lesson 03：Unary 完整往返 —— Status / deadline / cancel ===
// 目标：把 unary 的所有边角搞清楚。

// ── 概念点 ──
// 1. 业务错误用 grpc::Status 返回，不要抛异常 —— grpc 不会跨网络传 C++ 异常。
// 2. ServerContext::deadline() 暴露客户端要求的截止时间；超时时 IsCancelled() 变 true。
// 3. 长任务必须主动检查 IsCancelled，否则 deadline 到了 server 还在白干。

#include <chrono>
#include <iostream>
#include <thread>

#include <grpcpp/grpcpp.h>
#include "calc.pb.h"
#include "calc.grpc.pb.h"

class CalculatorImpl final : public calc::Calculator::Service {
    grpc::Status Divide(grpc::ServerContext* ctx,
                        const calc::DivideRequest* req,
                        calc::DivideReply* reply) override {
        // 故意慢一点，方便客户端演示 deadline 超时
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        // 长任务要主动检查 cancel/deadline。本例只算一次除法，没必要循环检查；
        // 但凡是循环、批处理、IO 等待的，每个 tick 都该 IsCancelled 一下。
        if (ctx->IsCancelled()) {
            return grpc::Status(grpc::StatusCode::CANCELLED, "client gave up");
        }

        if (req->divisor() == 0) {
            // 业务错误：用 INVALID_ARGUMENT + 可读 message。第 07 课讲怎么塞结构化 details
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "divisor must not be 0");
        }

        reply->set_quotient(req->dividend() / req->divisor());
        reply->set_remainder(req->dividend() % req->divisor());
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    CalculatorImpl svc;
    b.RegisterService(&svc);
    auto server = b.BuildAndStart();
    std::cout << "Calculator listening on 50051\n";
    server->Wait();
}
