// === Lesson 03：Unary 客户端——演示三种结果（OK / 业务错 / deadline 超时） ===

#include <chrono>
#include <iostream>

#include <grpcpp/grpcpp.h>
#include "calc.pb.h"
#include "calc.grpc.pb.h"

using namespace std::chrono_literals;

// 把一次 RPC 的样板封到函数里，方便对比三种场景
static void call(calc::Calculator::Stub& stub,
                 int64_t a, int64_t b,
                 std::chrono::milliseconds timeout,
                 const std::string& tag) {
    grpc::ClientContext ctx;
    // set_deadline = 客户端期望的硬截止；server 端通过 ctx.deadline() 拿到
    // 用 system_clock 的 now() + timeout 直观表示"再等多久"
    ctx.set_deadline(std::chrono::system_clock::now() + timeout);

    calc::DivideRequest req;
    req.set_dividend(a);
    req.set_divisor(b);
    calc::DivideReply rep;

    auto status = stub.Divide(&ctx, req, &rep);
    std::cout << "[" << tag << "] ";
    if (status.ok()) {
        std::cout << a << "/" << b << " = " << rep.quotient()
                  << " r=" << rep.remainder() << "\n";
    } else {
        // error_code() 返回的是 StatusCode 枚举；这里用 int 打方便看
        std::cout << "ERR code=" << status.error_code()
                  << " msg=\"" << status.error_message() << "\"\n";
    }
}

int main() {
    auto ch = grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials());
    auto stub = calc::Calculator::NewStub(ch);

    call(*stub, 10, 3, 1s,    "ok");        // 期望 OK
    call(*stub, 10, 0, 1s,    "biz-err");   // INVALID_ARGUMENT
    call(*stub, 10, 3, 50ms,  "deadline");  // server sleep 200ms，必然超时 → DEADLINE_EXCEEDED
}
