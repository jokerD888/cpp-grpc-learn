// === Lesson 09：Callback API（推荐的新写法） ===
// 目标：用 CallbackService + Reactor 写 unary 和 bidi，对比第 08 课感受爽快。

// ── 概念点 ──
// 1. CallbackService 是 protoc 生成的另一个基类（与 Service / AsyncService 并列）。
// 2. unary 直接重写方法 + 返回 reactor；grpc 内部线程池调度，业务无需写循环。
// 3. bidi 写一个继承 ServerBidiReactor 的类，重写 OnReadDone / OnWriteDone / OnDone 回调。

#include <iostream>
#include <memory>

#include <grpcpp/grpcpp.h>
#include <grpcpp/server_builder.h>
#include "echo.pb.h"
#include "echo.grpc.pb.h"

using grpc::CallbackServerContext;
using grpc::ServerUnaryReactor;
using grpc::ServerBidiReactor;

class EchoImpl final : public cbk::Echo::CallbackService {
public:
    // ── unary：函数体很短，写完 reply 调 Finish 就完事 ──
    ServerUnaryReactor* Say(CallbackServerContext* ctx,
                            const cbk::Req* req,
                            cbk::Rep* reply) override {
        reply->set_text("cb-echo: " + req->text());
        // DefaultReactor 是 grpc 内置的"没有自定义钩子"的 reactor
        auto* reactor = ctx->DefaultReactor();
        reactor->Finish(grpc::Status::OK);
        return reactor;
    }

    // ── bidi：写一个 reactor 类，状态机由回调驱动，没有自旋 / 死锁 ──
    ServerBidiReactor<cbk::Req, cbk::Rep>* Chat(CallbackServerContext*) override {
        class ChatReactor : public ServerBidiReactor<cbk::Req, cbk::Rep> {
        public:
            ChatReactor() {
                StartRead(&in_);  // 启动第一次读
            }
            // 收到一条客户端消息 → 处理 → 回写一条
            void OnReadDone(bool ok) override {
                if (!ok) {                  // 客户端 WritesDone 或断开
                    Finish(grpc::Status::OK);
                    return;
                }
                out_.set_text("cb-echo: " + in_.text());
                StartWrite(&out_);          // 触发 OnWriteDone
            }
            // 一次写完，再读下一条
            void OnWriteDone(bool ok) override {
                if (!ok) {
                    Finish(grpc::Status(grpc::StatusCode::UNKNOWN, "write failed"));
                    return;
                }
                StartRead(&in_);
            }
            // OnDone 是生命周期结束钩子，必须 delete this
            void OnDone() override { delete this; }
        private:
            cbk::Req in_;
            cbk::Rep out_;
        };
        return new ChatReactor();
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    EchoImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "Callback server listening on 50051\n";
    s->Wait();
}
