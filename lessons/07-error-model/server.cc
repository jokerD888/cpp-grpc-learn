// === Lesson 07：Error Model（rich error with details） ===
// 目标：StatusCode + 文本 message 不够用时，怎么传"结构化"错误细节给客户端。

// ── 概念点 ──
// 1. grpc::Status 三部分：code、message、error_details(string，任意二进制)。
// 2. 业内惯例：把 google.rpc.Status 序列化进 error_details；本课用自定义 BadRequest 演示思路一致。
// 3. 客户端 status.error_details() 拿到 bytes，自己 ParseFromString 还原。

#include <iostream>

#include <grpcpp/grpcpp.h>
#include "order.pb.h"
#include "order.grpc.pb.h"

class OrderImpl final : public orderx::OrderSvc::Service {
    grpc::Status Create(grpc::ServerContext*,
                        const orderx::CreateRequest* req,
                        orderx::CreateReply* reply) override {
        // 收集所有违规字段，一次性返回。这是 rich error 相对 SimpleStatus 的最大优势：
        // 客户端能一次拿到所有错误，而不是改一个跑一次再发现下一个。
        orderx::BadRequest details;
        if (req->sku().empty()) {
            auto* v = details.add_violations();
            v->set_field("sku");
            v->set_description("must not be empty");
        }
        if (req->qty() <= 0) {
            auto* v = details.add_violations();
            v->set_field("qty");
            v->set_description("must be > 0");
        }

        if (details.violations_size() > 0) {
            std::string buf;
            details.SerializeToString(&buf);
            // grpc::Status 的第三个参数：error_details。grpc 会把它通过
            // grpc-status-details-bin trailer header 送给客户端。
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                                "bad request, see details", buf);
        }

        reply->set_order_id("ord-" + req->sku() + "-" + std::to_string(req->qty()));
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    OrderImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "OrderSvc listening on 50051\n";
    s->Wait();
}
