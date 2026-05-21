// === Lesson 06：Metadata + Deadline 客户端 ===

#include <chrono>
#include <iostream>

#include <grpcpp/grpcpp.h>
#include "auth.pb.h"
#include "auth.grpc.pb.h"

using namespace std::chrono_literals;

static void call(auth::Profile::Stub& stub, const std::string& token) {
    grpc::ClientContext ctx;
    ctx.set_deadline(std::chrono::system_clock::now() + 2s);

    // AddMetadata: key 强制小写（grpc 内部会转），value 任意 ASCII（二进制要 -bin 后缀+base64）
    ctx.AddMetadata("authorization", token);
    ctx.AddMetadata("x-client-version", "0.1.0");

    auth::Empty req;
    auth::User user;
    auto status = stub.Whoami(&ctx, req, &user);

    if (!status.ok()) {
        std::cerr << "[" << token << "] err: code=" << status.error_code()
                  << " msg=" << status.error_message() << "\n";
        return;
    }

    // 收 server 端 initial metadata
    const auto& init = ctx.GetServerInitialMetadata();
    auto reg = init.find("x-server-region");
    std::cout << "[" << token << "] user=" << user.id() << " role=" << user.role();
    if (reg != init.end())
        std::cout << " region=" << std::string(reg->second.data(), reg->second.length());

    // trailing metadata 必须在 RPC 完成后才能读
    const auto& tr = ctx.GetServerTrailingMetadata();
    auto rid = tr.find("x-request-id");
    if (rid != tr.end())
        std::cout << " reqid=" << std::string(rid->second.data(), rid->second.length());
    std::cout << "\n";
}

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = auth::Profile::NewStub(ch);
    call(*stub, "Bearer secret");   // 期望 OK
    call(*stub, "Bearer wrong");    // 期望 PERMISSION_DENIED(7)
}
