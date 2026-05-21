// === Lesson 10：Interceptor —— 服务端 ===
// 目标：用拦截器做"全局日志"，业务代码零改动。

// ── 概念点 ──
// 1. ServerInterceptor 用来在 RPC 进/出 server 时插逻辑：日志、鉴权、限流、metric。
// 2. 关键 hook：PRE_RECV_INITIAL_METADATA、POST_SEND_STATUS。
// 3. ServerInterceptorFactoryInterface 给每个 RPC 造一个新拦截器实例。

#include <chrono>
#include <iostream>
#include <memory>

#include <grpcpp/grpcpp.h>
#include <grpcpp/support/server_interceptor.h>
#include "svc.pb.h"
#include "svc.grpc.pb.h"

using grpc::experimental::InterceptionHookPoints;

class LoggingInterceptor : public grpc::experimental::Interceptor {
public:
    explicit LoggingInterceptor(grpc::experimental::ServerRpcInfo* info)
        : info_(info), start_(std::chrono::steady_clock::now()) {}

    void Intercept(grpc::experimental::InterceptorBatchMethods* m) override {
        if (m->QueryInterceptionHookPoint(InterceptionHookPoints::PRE_RECV_INITIAL_METADATA)) {
            std::cout << "[itc] -> " << info_->method() << "\n";
        }
        if (m->QueryInterceptionHookPoint(InterceptionHookPoints::POST_SEND_STATUS)) {
            auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - start_).count();
            std::cout << "[itc] <- " << info_->method() << " took " << us << "us\n";
        }
        m->Proceed();  // 必须 Proceed，否则 RPC 卡死
    }
private:
    grpc::experimental::ServerRpcInfo* info_;
    std::chrono::steady_clock::time_point start_;
};

// 工厂：每个 RPC 都会调 CreateServerInterceptor 生成一个新实例
class LoggingFactory : public grpc::experimental::ServerInterceptorFactoryInterface {
public:
    grpc::experimental::Interceptor* CreateServerInterceptor(
            grpc::experimental::ServerRpcInfo* info) override {
        return new LoggingInterceptor(info);
    }
};

class SvcImpl final : public itc::Svc::Service {
    grpc::Status Ping(grpc::ServerContext*, const itc::Empty*, itc::Empty*) override {
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    SvcImpl svc;
    b.RegisterService(&svc);

    // 注册拦截器工厂列表（顺序决定执行顺序）
    std::vector<std::unique_ptr<grpc::experimental::ServerInterceptorFactoryInterface>> factories;
    factories.emplace_back(std::make_unique<LoggingFactory>());
    b.experimental().SetInterceptorCreators(std::move(factories));

    auto s = b.BuildAndStart();
    std::cout << "Svc with interceptor on 50051\n";
    s->Wait();
}
