// === Lesson 04：Server Streaming ===
// 目标：服务端持续 Write 多条 Event，客户端用 Reader 循环 Read。

// ── 概念点 ──
// 1. 同步 server streaming 方法签名：返回 Status，第三个参数变 ServerWriter<Event>*。
// 2. Write 阻塞直到对方收下；Write 失败=对端断开，应 break 让函数返回，框架自动 finish。
// 3. 长流要每次 Write 后检查 IsCancelled，否则 client 关连接 server 还在白发。

#include <chrono>
#include <iostream>
#include <thread>

#include <grpcpp/grpcpp.h>
#include "feed.pb.h"
#include "feed.grpc.pb.h"

class FeedImpl final : public feed::Feed::Service {
    grpc::Status Subscribe(grpc::ServerContext* ctx,
                           const feed::SubscribeRequest* req,
                           grpc::ServerWriter<feed::Event>* writer) override {
        const int max = req->max_events() > 0 ? req->max_events() : 5;
        for (int i = 0; i < max; ++i) {
            // 每秒一条；真实场景这里可能是 kafka consumer / DB tail 等
            std::this_thread::sleep_for(std::chrono::milliseconds(300));

            // cancel 检查放在每次 Write 前，防止 client 已经走了我们还在算
            if (ctx->IsCancelled()) return grpc::Status::CANCELLED;

            feed::Event e;
            e.set_ts_millis(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
            e.set_payload("event-" + std::to_string(i) + "@" + req->topic());

            // Write 返回 false 通常代表对端关连接；继续 Write 没意义
            if (!writer->Write(e)) break;
        }
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    FeedImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "Feed listening on 50051\n";
    s->Wait();
}
