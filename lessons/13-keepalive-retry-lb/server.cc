// === Lesson 13：Keepalive / Retry / LB（服务端） ===
// 目标：演示 server 端 keepalive 设置；让 Ping 50% 概率返回 UNAVAILABLE，触发客户端 retry。

#include <atomic>
#include <iostream>
#include <random>

#include <grpcpp/grpcpp.h>
#include "svc.pb.h"
#include "svc.grpc.pb.h"

class SvcImpl final : public lb::Svc::Service {
    std::atomic<int> count_{0};
    grpc::Status Ping(grpc::ServerContext*, const lb::Empty*, lb::Empty*) override {
        int n = ++count_;
        // 第 1/3/5/... 次失败，2/4/6/... 成功；让 retry policy 看到"重试就成"
        if (n % 2 == 1) {
            return grpc::Status(grpc::StatusCode::UNAVAILABLE, "synthetic flap");
        }
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());

    // server 端 keepalive：grpc 会主动发 PING 帧检测半关 TCP
    // 这两个值是常用配置，太短会浪费带宽，太长检测不到僵尸连接
    b.AddChannelArgument(GRPC_ARG_KEEPALIVE_TIME_MS, 30'000);     // 30s 一个 PING
    b.AddChannelArgument(GRPC_ARG_KEEPALIVE_TIMEOUT_MS, 10'000);  // PING 10s 没回就断
    b.AddChannelArgument(GRPC_ARG_KEEPALIVE_PERMIT_WITHOUT_CALLS, 1);  // 没活跃 RPC 也允许 PING

    SvcImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "Svc on 50051 (flapping)\n";
    s->Wait();
}
