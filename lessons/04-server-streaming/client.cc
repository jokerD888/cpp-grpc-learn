// === Lesson 04：Server Streaming 客户端 ===

#include <iostream>

#include <grpcpp/grpcpp.h>
#include "feed.pb.h"
#include "feed.grpc.pb.h"

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = feed::Feed::NewStub(ch);

    grpc::ClientContext ctx;
    feed::SubscribeRequest req;
    req.set_topic("market");
    req.set_max_events(3);

    // 同步 server streaming 客户端：Subscribe 不直接返回 Status，
    // 而是返回 unique_ptr<ClientReader<Event>>，要循环 Read 到 false 再 Finish。
    std::unique_ptr<grpc::ClientReader<feed::Event>> reader(stub->Subscribe(&ctx, req));

    feed::Event e;
    while (reader->Read(&e)) {
        std::cout << "got: " << e.payload() << " @ " << e.ts_millis() << "\n";
    }

    // 流结束后必须调 Finish 拿最终 Status；不调会泄漏 RPC 资源
    auto status = reader->Finish();
    if (!status.ok()) {
        std::cerr << "stream ended with error: " << status.error_message() << "\n";
        return 1;
    }
    std::cout << "stream ok\n";
}
