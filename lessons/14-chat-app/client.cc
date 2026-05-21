// === Lesson 14：ChatRoom 客户端（命令行交互式） ===
// 用 sync bidi（第 05 课的写法）写 client，简单粗暴；正经客户端会用 callback reactor。
// stdin 输入一行就发一条 ChatMsg；同时读线程把广播打印出来。

#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <grpcpp/grpcpp.h>
#include "chat.pb.h"
#include "chat.grpc.pb.h"

int main(int argc, char** argv) {
    const std::string user = argc > 1 ? argv[1] : "anon";
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = chat::ChatRoom::NewStub(ch);

    grpc::ClientContext ctx;
    ctx.AddMetadata("authorization", "Bearer demo");  // 与 server 校验值一致

    std::unique_ptr<grpc::ClientReaderWriter<chat::ChatMsg, chat::ChatMsg>>
        stream(stub->Stream(&ctx));

    std::atomic<bool> stop{false};

    // 读线程：把服务端广播打到 stdout
    std::thread reader([&]{
        chat::ChatMsg in;
        while (!stop && stream->Read(&in)) {
            std::cout << "[" << in.user() << "@" << in.ts_ms() << "] "
                      << in.body() << "\n" << std::flush;
        }
    });

    // 主线程：从 stdin 读，发到 server
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "/quit") break;
        chat::ChatMsg out;
        out.set_user(user);
        out.set_body(line);
        if (!stream->Write(out)) break;
    }
    stream->WritesDone();
    stop = true;
    reader.join();
    auto status = stream->Finish();
    std::cout << "bye, status=" << (status.ok() ? "OK" : status.error_message()) << "\n";
}
