// === Lesson 14：实战 ChatRoom（bidi 广播 + token 鉴权） ===
// 目标：综合用上 04（streaming）/ 06（metadata）/ 09（callback API）/ 10（思路：拦截器）。
// 简化：本课不开 TLS（单独跑通即可），鉴权用 metadata 而非 interceptor，便于阅读。

// ── 概念点 ──
// 1. 用 callback API 的 ServerBidiReactor 写广播服务，每个连接一个 reactor 实例。
// 2. ChatRoom 维护一个 reactor 列表 + 互斥锁，新消息进来时遍历广播。
// 3. 鉴权在第一次 OnReadDone 之前？不行——metadata 在 ctx 上，启动时即可读。
//    所以构造时立刻校验 token。

#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_set>

#include <grpcpp/grpcpp.h>
#include "chat.pb.h"
#include "chat.grpc.pb.h"

class ChatReactor;

// 房间：管理所有在线 reactor，承担广播
class Room {
public:
    void Join(ChatReactor* r) {
        std::lock_guard lk(mu_);
        members_.insert(r);
    }
    void Leave(ChatReactor* r) {
        std::lock_guard lk(mu_);
        members_.erase(r);
    }
    // 广播：复制一份 set 在锁外发，避免 Write 阻塞持锁
    void Broadcast(const chat::ChatMsg& msg);
private:
    std::mutex mu_;
    std::unordered_set<ChatReactor*> members_;
};

class ChatReactor : public grpc::ServerBidiReactor<chat::ChatMsg, chat::ChatMsg> {
public:
    ChatReactor(Room* room, grpc::CallbackServerContext* ctx)
        : room_(room) {
        // ── 鉴权：从 client_metadata 读 authorization ──
        const auto& md = ctx->client_metadata();
        auto it = md.find("authorization");
        if (it == md.end() || std::string(it->second.data(), it->second.length()) != "Bearer demo") {
            // Finish 后 OnDone 仍会被调，标记一下避免后续操作崩
            authed_ = false;
            Finish(grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "bad token"));
            return;
        }
        authed_ = true;
        room_->Join(this);
        StartRead(&in_);
    }

    void OnReadDone(bool ok) override {
        if (!ok) {              // 客户端 WritesDone 或断开
            Finish(grpc::Status::OK);
            return;
        }
        in_.set_ts_ms(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        room_->Broadcast(in_);  // 广播给所有人（含自己）
        StartRead(&in_);
    }

    // SendMsg 由 Room::Broadcast 调用：把 out 拷一份到 outbox 然后 StartWrite
    // 这里偷懒：用 mutex 串行化写。生产应使用无锁队列。
    void SendMsg(const chat::ChatMsg& m) {
        if (!authed_) return;
        std::lock_guard lk(write_mu_);
        if (writing_) {
            pending_ = m;
            has_pending_ = true;
            return;
        }
        out_ = m;
        writing_ = true;
        StartWrite(&out_);
    }

    void OnWriteDone(bool ok) override {
        std::lock_guard lk(write_mu_);
        writing_ = false;
        if (!ok) return;
        if (has_pending_) {
            has_pending_ = false;
            out_ = pending_;
            writing_ = true;
            StartWrite(&out_);
        }
    }

    void OnDone() override {
        if (authed_) room_->Leave(this);
        delete this;
    }

private:
    Room* room_;
    bool authed_{false};
    chat::ChatMsg in_, out_, pending_;
    std::mutex write_mu_;
    bool writing_{false};
    bool has_pending_{false};
};

void Room::Broadcast(const chat::ChatMsg& msg) {
    std::vector<ChatReactor*> snapshot;
    {
        std::lock_guard lk(mu_);
        snapshot.assign(members_.begin(), members_.end());
    }
    for (auto* r : snapshot) r->SendMsg(msg);
}

class ChatImpl final : public chat::ChatRoom::CallbackService {
public:
    grpc::ServerBidiReactor<chat::ChatMsg, chat::ChatMsg>* Stream(
            grpc::CallbackServerContext* ctx) override {
        return new ChatReactor(&room_, ctx);
    }
private:
    Room room_;
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    ChatImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "ChatRoom on 50051 (token = 'Bearer demo')\n";
    s->Wait();
}
