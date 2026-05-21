// === Lesson 08：Async API（CompletionQueue + tag 状态机） ===
// 目标：理解 grpc 异步是怎么用 CQ 把"事件"派发的，以及为啥要写状态机。

// ── 概念点 ──
// 1. async server 的核心循环：cq_->Next(&tag, &ok)。每条 RPC 对应一个 tag 对象，
//    每次 ok=true 表示该 tag 上的某个步骤完成（如收完请求、写完回包）。
// 2. 我们用一个 CallData 类承载状态机：CREATE → PROCESS → FINISH。
// 3. 关键模式：每接收一个 PROCESS 状态的 tag，立刻 spawn 下一个 CallData 排队接客，
//    保证 server 永远有空 slot。

#include <iostream>
#include <memory>
#include <string>

#include <grpcpp/grpcpp.h>
#include <grpcpp/server_builder.h>
#include "echo.pb.h"
#include "echo.grpc.pb.h"

class CallData {
public:
    CallData(echox::Echo::AsyncService* svc, grpc::ServerCompletionQueue* cq)
        : service_(svc), cq_(cq), responder_(&ctx_), status_(CREATE) {
        Proceed();
    }

    void Proceed() {
        if (status_ == CREATE) {
            status_ = PROCESS;
            // 把"我准备好接 Say 调用了"通知 grpc，tag = this
            // grpc 收到一个真实的 RPC 后，会把这个 tag 投回 cq，让我们进入 PROCESS
            service_->RequestSay(&ctx_, &request_, &responder_, cq_, cq_, this);
        } else if (status_ == PROCESS) {
            // 立刻 spawn 一个新 CallData 接下一个客，否则我们处理时新 RPC 无人接
            new CallData(service_, cq_);

            // 真正的业务
            reply_.set_text("async-echo: " + request_.text());
            status_ = FINISH;
            // 异步写回，写完 grpc 会再把 tag 投回 cq，触发 FINISH
            responder_.Finish(reply_, grpc::Status::OK, this);
        } else {  // FINISH
            // 写完了，清理自己。这是为啥要 new + delete this 的原因：CallData 生命周期由 cq 主导
            delete this;
        }
    }

private:
    echox::Echo::AsyncService* service_;
    grpc::ServerCompletionQueue* cq_;
    grpc::ServerContext ctx_;
    echox::Req request_;
    echox::Rep reply_;
    grpc::ServerAsyncResponseWriter<echox::Rep> responder_;
    enum Status { CREATE, PROCESS, FINISH };
    Status status_;
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());

    echox::Echo::AsyncService service;          // 注意是 AsyncService，不是 Service
    b.RegisterService(&service);
    auto cq = b.AddCompletionQueue();           // 注册一个 CQ；可以多个，做多 worker
    auto server = b.BuildAndStart();
    std::cout << "Async server listening on 50051\n";

    // 第一个 CallData：先放一个进 cq，确保有 slot 接客
    new CallData(&service, cq.get());

    void* tag;
    bool ok;
    // 主循环：Next 会阻塞直到 cq 有事件。ok=false 通常代表 RPC 被取消/超时
    while (cq->Next(&tag, &ok)) {
        // 不管 ok 真假，都把 tag 还给 CallData 处理；FINISH 阶段会 delete this
        static_cast<CallData*>(tag)->Proceed();
    }
}
