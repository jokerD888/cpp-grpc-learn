// === Lesson 06：Metadata（含 trailing） + Deadline 传播 ===
// 目标：把"侧带"信息看明白——身份/超时/请求 id 不应放在 message 里，应放 metadata。

// ── 概念点 ──
// 1. metadata = HTTP/2 header，分 initial（一来就发）和 trailing（响应结束时发）。
// 2. 二进制 key 必须以 -bin 结尾，否则 grpc 强制要求 ASCII 文本 value。
// 3. server 用 ServerContext::AddInitialMetadata / AddTrailingMetadata 回送。

#include <iostream>
#include <chrono>

#include <grpcpp/grpcpp.h>
#include "auth.pb.h"
#include "auth.grpc.pb.h"

class ProfileImpl final : public auth::Profile::Service {
    grpc::Status Whoami(grpc::ServerContext* ctx,
                        const auth::Empty*,
                        auth::User* user) override {
        // 1. 读客户端送来的 metadata（multimap，key 已被 grpc 强制转小写）
        const auto& md = ctx->client_metadata();
        auto it = md.find("authorization");
        if (it == md.end()) {
            return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "missing authorization");
        }
        // grpc::string_ref 不是 std::string，不能直接 ==，用 .data()/.length()
        std::string token(it->second.data(), it->second.length());
        if (token != "Bearer secret") {
            return grpc::Status(grpc::StatusCode::PERMISSION_DENIED, "bad token");
        }

        // 2. 看客户端 deadline 还剩多久（演示客户端 → 服务端的超时传播）
        auto remain = ctx->deadline() - std::chrono::system_clock::now();
        auto remain_ms = std::chrono::duration_cast<std::chrono::milliseconds>(remain).count();
        std::cout << "[server] remain ms: " << remain_ms << "\n";

        // 3. 回送 initial metadata（要在写 reply 前发；某些 API 形态下还可显式 SendInitialMetadata）
        ctx->AddInitialMetadata("x-server-region", "cn-east-1");

        user->set_id("u-42");
        user->set_role("admin");

        // 4. trailing metadata 在 RPC 结束时发，常用于 trace id、计费量等
        ctx->AddTrailingMetadata("x-request-id", "req-abc");
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    ProfileImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "Profile listening on 50051\n";
    s->Wait();
}
