// === Lesson 10：Interceptor —— 客户端 ===
// 客户端拦截器演示：自动给每个 RPC 加 trace-id metadata。

#include <iostream>
#include <memory>

#include <grpcpp/grpcpp.h>
#include <grpcpp/support/client_interceptor.h>
#include "svc.pb.h"
#include "svc.grpc.pb.h"

using grpc::experimental::InterceptionHookPoints;

class TraceInterceptor : public grpc::experimental::Interceptor {
public:
    void Intercept(grpc::experimental::InterceptorBatchMethods* m) override {
        // 在初始 metadata 出门前注入 x-trace-id
        if (m->QueryInterceptionHookPoint(InterceptionHookPoints::PRE_SEND_INITIAL_METADATA)) {
            auto* md = m->GetSendInitialMetadata();
            if (md) md->insert({"x-trace-id", "trace-" + std::to_string(rand() % 10000)});
        }
        m->Proceed();
    }
};

class TraceFactory : public grpc::experimental::ClientInterceptorFactoryInterface {
public:
    grpc::experimental::Interceptor* CreateClientInterceptor(
            grpc::experimental::ClientRpcInfo*) override {
        return new TraceInterceptor();
    }
};

int main() {
    std::vector<std::unique_ptr<grpc::experimental::ClientInterceptorFactoryInterface>> factories;
    factories.emplace_back(std::make_unique<TraceFactory>());

    // CreateCustomChannelWithInterceptors：把拦截器装到 channel 上，所有 stub 共享
    auto ch = grpc::experimental::CreateCustomChannelWithInterceptors(
        "localhost:50051", grpc::InsecureChannelCredentials(),
        grpc::ChannelArguments{}, std::move(factories));

    auto stub = itc::Svc::NewStub(ch);

    for (int i = 0; i < 3; ++i) {
        grpc::ClientContext ctx;
        itc::Empty req, rep;
        auto status = stub->Ping(&ctx, req, &rep);
        std::cout << "[client] ping #" << i
                  << (status.ok() ? " ok" : " err") << "\n";
    }
}
