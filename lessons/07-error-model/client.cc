// === Lesson 07：Error Model 客户端 ===

#include <iostream>

#include <grpcpp/grpcpp.h>
#include "order.pb.h"
#include "order.grpc.pb.h"

static void call(orderx::OrderSvc::Stub& stub,
                 const std::string& sku, int qty,
                 const std::string& tag) {
    grpc::ClientContext ctx;
    orderx::CreateRequest req;
    req.set_sku(sku);
    req.set_qty(qty);
    orderx::CreateReply reply;
    auto status = stub.Create(&ctx, req, &reply);

    std::cout << "[" << tag << "] ";
    if (status.ok()) {
        std::cout << "ok: " << reply.order_id() << "\n";
        return;
    }
    std::cout << "code=" << status.error_code()
              << " msg=" << status.error_message();

    // 关键：error_details() 是 std::string（bytes 容器），自己解
    if (!status.error_details().empty()) {
        orderx::BadRequest br;
        if (br.ParseFromString(status.error_details())) {
            for (const auto& v : br.violations()) {
                std::cout << "\n  - " << v.field() << ": " << v.description();
            }
        }
    }
    std::cout << "\n";
}

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = orderx::OrderSvc::NewStub(ch);
    call(*stub, "BOOK-1", 2, "ok");
    call(*stub, "",       0, "double-bad");  // 期望两条 violation
}
