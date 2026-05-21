// === Lesson 12：占位 client ===
// 真客户端用命令行工具：grpc_health_probe / grpcurl。这里只打印用法提示。

#include <iostream>
int main() {
    std::cout <<
        "Lesson 12 用命令行工具调试，不是 C++ 客户端。容器里运行：\n"
        "  grpc_health_probe -addr=localhost:50051\n"
        "    → 期望: status: SERVING\n"
        "  grpc_health_probe -addr=localhost:50051 -service=biz.Biz\n"
        "    → 期望: status: SERVING\n"
        "  grpcurl -plaintext localhost:50051 list\n"
        "    → 列出 biz.Biz / grpc.health.v1.Health / grpc.reflection.v1alpha.ServerReflection\n"
        "  grpcurl -plaintext localhost:50051 biz.Biz/Hello\n"
        "    → 拿到 {\"text\":\"hi from biz\"}（无需本地 .proto）\n";
}
