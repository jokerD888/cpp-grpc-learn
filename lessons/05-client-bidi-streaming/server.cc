// === Lesson 05：Client streaming + Bidi streaming（服务端） ===
// 一课吃下两种流：上传日志（client→server）、回声聊天（双向）。

// ── 概念点 ──
// 1. Client streaming server 端：第 2 个参数变 ServerReader<X>*，循环 Read 直到 false 即客户端 WritesDone。
// 2. Bidi server 端：参数是 ServerReaderWriter<W,R>*，读写顺序由业务定，不同步。
// 3. 同步 bidi 在一个线程里读写会自锁；本课偷懒用"读一条→写一条"模式（半双工）；真双工要起线程。

#include <iostream>

#include <grpcpp/grpcpp.h>
#include "chat.pb.h"
#include "chat.grpc.pb.h"

class ChatImpl final : public chatdemo::Chat::Service {
    // ── client streaming ──
    grpc::Status UploadLogs(grpc::ServerContext*,
                            grpc::ServerReader<chatdemo::LogLine>* reader,
                            chatdemo::UploadSummary* summary) override {
        chatdemo::LogLine line;
        int lines = 0, bytes = 0;
        while (reader->Read(&line)) {  // 客户端 WritesDone() 会让 Read 返回 false
            ++lines;
            bytes += line.text().size();
            std::cout << "[server] log: " << line.text() << "\n";
        }
        summary->set_lines(lines);
        summary->set_bytes(bytes);
        return grpc::Status::OK;
    }

    // ── bidi streaming ──
    grpc::Status Echo(grpc::ServerContext*,
                      grpc::ServerReaderWriter<chatdemo::Message,
                                               chatdemo::Message>* stream) override {
        // 半双工：每收到一条就回一条。真双工聊天需要单独 reader/writer 线程。
        chatdemo::Message in;
        while (stream->Read(&in)) {
            chatdemo::Message out;
            out.set_from("server");
            out.set_body("echo: " + in.body());
            if (!stream->Write(out)) break;  // 对端断了
        }
        return grpc::Status::OK;
    }
};

int main() {
    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    ChatImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "Chat listening on 50051\n";
    s->Wait();
}
