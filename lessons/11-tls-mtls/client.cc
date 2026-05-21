// === Lesson 11：TLS + mTLS（客户端） ===

#include <fstream>
#include <iostream>
#include <sstream>

#include <grpcpp/grpcpp.h>
#include "secret.pb.h"
#include "secret.grpc.pb.h"

static std::string read_file(const std::string& p) {
    std::ifstream f(p);
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}

int main() {
    const std::string base = "lessons/11-tls-mtls/certs/";
    grpc::SslCredentialsOptions opts;
    opts.pem_root_certs = read_file(base + "ca.crt");      // 验 server 证书的 CA
    // 客户端证书：mTLS 必备
    opts.pem_private_key = read_file(base + "client.key");
    opts.pem_cert_chain  = read_file(base + "client.crt");

    auto creds = grpc::SslCredentials(opts);

    // target 必须匹配 server 证书的 CN/SAN，否则握手失败（这就是为啥脚本里写 SAN=localhost,127.0.0.1）
    auto ch = grpc::CreateChannel("localhost:50051", creds);
    auto stub = sec::Secret::NewStub(ch);

    grpc::ClientContext ctx;
    sec::Empty req;
    sec::Reply rep;
    auto status = stub->Get(&ctx, req, &rep);
    if (!status.ok()) {
        std::cerr << "ERR: " << status.error_message() << "\n";
        return 1;
    }
    std::cout << "secret: " << rep.data() << "\n";
}
