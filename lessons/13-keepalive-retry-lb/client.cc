// === Lesson 13：Keepalive / Retry / LB（客户端） ===
// 目标：通过 service config（JSON）开启 retry，看 grpc 自动把 UNAVAILABLE 重试成 OK。

#include <iostream>

#include <grpcpp/grpcpp.h>
#include "svc.pb.h"
#include "svc.grpc.pb.h"

int main() {
    // service config = 一段 JSON，告诉 grpc："对哪些方法、什么错误码、怎么 retry"。
    // 这里对 lb.Svc 的所有方法启用 retry：最多 4 次，初始退避 0.1s，UNAVAILABLE 就重试。
    static const char* kServiceConfig = R"json({
        "methodConfig": [{
            "name": [{"service": "lb.Svc"}],
            "retryPolicy": {
                "maxAttempts": 4,
                "initialBackoff": "0.1s",
                "maxBackoff": "1s",
                "backoffMultiplier": 2.0,
                "retryableStatusCodes": ["UNAVAILABLE"]
            }
        }],
        "loadBalancingConfig": [{"round_robin":{}}]
    })json";

    grpc::ChannelArguments args;
    args.SetServiceConfigJSON(kServiceConfig);

    // 客户端 keepalive：和 server 端类似，让 client 主动探活长连接
    args.SetInt(GRPC_ARG_KEEPALIVE_TIME_MS, 30'000);
    args.SetInt(GRPC_ARG_KEEPALIVE_TIMEOUT_MS, 10'000);
    args.SetInt(GRPC_ARG_KEEPALIVE_PERMIT_WITHOUT_CALLS, 1);

    auto ch = grpc::CreateCustomChannel(
        "localhost:50051", grpc::InsecureChannelCredentials(), args);
    auto stub = lb::Svc::NewStub(ch);

    // server 设计成"奇数次 fail / 偶数次 OK"。开启 retry 后，每次 Ping 应该都成功。
    for (int i = 0; i < 5; ++i) {
        grpc::ClientContext ctx;
        lb::Empty req, rep;
        auto status = stub->Ping(&ctx, req, &rep);
        std::cout << "ping #" << i
                  << " -> " << (status.ok() ? "OK" : "FAIL: " + status.error_message())
                  << "\n";
    }
}
