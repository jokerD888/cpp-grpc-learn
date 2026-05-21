// === Lesson 12：Health Check + Reflection ===
// 目标：让 grpc_health_probe 能探活；让 grpcurl 不要 .proto 也能调你的服务。

// ── 概念点 ──
// 1. Health Service：grpc 标准服务（grpc.health.v1.Health），方法 Check/Watch。
//    第三方探活工具用它判 ready/live。EnableDefaultHealthCheckService 一行打开。
// 2. Server Reflection：让客户端运行时拉到服务的 .proto 描述。InitProtoReflectionServerBuilderPlugin。
// 3. 两者都是 grpc 自带库，链 gRPC::grpc++_reflection 即可。

#include <iostream>

#include <grpcpp/grpcpp.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>
#include <grpcpp/health_check_service_interface.h>
#include "biz.pb.h"
#include "biz.grpc.pb.h"

class BizImpl final : public biz::Biz::Service {
    grpc::Status Hello(grpc::ServerContext*, const biz::Empty*, biz::Reply* r) override {
        r->set_text("hi from biz");
        return grpc::Status::OK;
    }
};

int main() {
    // 1. 打开 health service。打开后会自动注册 grpc.health.v1.Health
    grpc::EnableDefaultHealthCheckService(true);

    // 2. 打开 reflection。grpcurl/grpcui 等工具就能不带 .proto 调你
    grpc::reflection::InitProtoReflectionServerBuilderPlugin();

    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    BizImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();

    // 上线后把自己的健康状态置为 SERVING；准备退出前置 NOT_SERVING 让 LB 摘流量
    auto* health = s->GetHealthCheckService();
    health->SetServingStatus("biz.Biz", true);

    std::cout << "biz on 50051; health + reflection enabled\n";
    s->Wait();
}
