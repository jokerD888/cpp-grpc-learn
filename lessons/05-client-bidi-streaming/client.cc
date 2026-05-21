// === Lesson 05：Client streaming + Bidi streaming（客户端） ===

#include <iostream>
#include <thread>

#include <grpcpp/grpcpp.h>
#include "chat.pb.h"
#include "chat.grpc.pb.h"

static void demoUpload(chatdemo::Chat::Stub& stub) {
    grpc::ClientContext ctx;
    chatdemo::UploadSummary summary;
    // client streaming 客户端：返回 unique_ptr<ClientWriter<X>>
    std::unique_ptr<grpc::ClientWriter<chatdemo::LogLine>> writer(
        stub.UploadLogs(&ctx, &summary));

    for (auto* s : {"start app", "open db", "ready"}) {
        chatdemo::LogLine l; l.set_text(s);
        if (!writer->Write(l)) break;
    }
    // 关键：WritesDone 告诉 server "我不再写了"，对端 Read 才会返回 false
    writer->WritesDone();
    auto status = writer->Finish();
    std::cout << "[upload] lines=" << summary.lines()
              << " bytes=" << summary.bytes()
              << " status=" << (status.ok() ? "OK" : status.error_message()) << "\n";
}

static void demoEcho(chatdemo::Chat::Stub& stub) {
    grpc::ClientContext ctx;
    // bidi 客户端：返回 unique_ptr<ClientReaderWriter<W,R>>
    std::unique_ptr<grpc::ClientReaderWriter<chatdemo::Message, chatdemo::Message>>
        stream(stub.Echo(&ctx));

    // 起一个线程负责写，主线程读，避免死锁。这是 sync bidi 的标准模式。
    std::thread writer([&]{
        for (auto* msg : {"hi", "how", "bye"}) {
            chatdemo::Message m; m.set_from("client"); m.set_body(msg);
            stream->Write(m);
        }
        stream->WritesDone();
    });

    chatdemo::Message in;
    while (stream->Read(&in)) {
        std::cout << "[echo] <- " << in.from() << ": " << in.body() << "\n";
    }
    writer.join();
    auto status = stream->Finish();
    if (!status.ok()) std::cerr << "echo err: " << status.error_message() << "\n";
}

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = chatdemo::Chat::NewStub(ch);
    demoUpload(*stub);
    demoEcho(*stub);
}
