// === Lesson 11：TLS + mTLS（服务端） ===
// 目标：用自签 CA 给 grpc 套 TLS，并演示 mTLS（客户端也持证书）。

// ── 概念点 ──
// 1. SslServerCredentialsOptions：cert pair（server crt+key）+ root CA（mTLS 时用来验客户端）。
// 2. force_client_auth = true 开 mTLS；false 时只单向 TLS（仅 client 验 server）。
// 3. 文件路径相对于运行目录，所以建议用绝对或相对仓库根的固定路径。

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <grpcpp/grpcpp.h>
#include "secret.pb.h"
#include "secret.grpc.pb.h"

static std::string read_file(const std::string& p) {
    std::ifstream f(p);
    if (!f) throw std::runtime_error("cannot open " + p);
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}

class SecretImpl final : public sec::Secret::Service {
    grpc::Status Get(grpc::ServerContext* ctx, const sec::Empty*, sec::Reply* r) override {
        // mTLS 下能从 AuthContext 拿到对端证书的 CN/SAN
        auto auth = ctx->auth_context();
        auto ids = auth->GetPeerIdentity();  // 返回 vector<string_ref>，通常含 CN
        std::string cn = ids.empty() ? "(anonymous)" :
            std::string(ids[0].data(), ids[0].length());
        r->set_data("hello " + cn);
        return grpc::Status::OK;
    }
};

int main() {
    const std::string base = "lessons/11-tls-mtls/certs/";
    grpc::SslServerCredentialsOptions opts;
    opts.pem_root_certs = read_file(base + "ca.crt");      // 验 client 证书的 CA
    opts.pem_key_cert_pairs.push_back({read_file(base + "server.key"),
                                       read_file(base + "server.crt")});
    // 改成 false 则关闭 mTLS（仅 server 提供证书）
    opts.client_certificate_request =
        GRPC_SSL_REQUEST_AND_REQUIRE_CLIENT_CERTIFICATE_AND_VERIFY;

    grpc::ServerBuilder b;
    b.AddListeningPort("0.0.0.0:50051", grpc::SslServerCredentials(opts));
    SecretImpl svc;
    b.RegisterService(&svc);
    auto s = b.BuildAndStart();
    std::cout << "TLS server on 50051 (mTLS required)\n";
    s->Wait();
}
