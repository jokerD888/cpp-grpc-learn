# 基础镜像：官方 grpc/cxx 镜像没有，社区维护的 namely/protoc-all 又只含 protoc，
# 这里直接用 Debian + 源码编译的方式，保证拿到最新 grpc + C++20。
FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive
# 1. 系统依赖：编译 grpc 需要的工具链
#    - build-essential: gcc/g++/make
#    - cmake/ninja: 构建系统
#    - git: 拉 grpc submodule
#    - pkg-config + libssl-dev: TLS 这一课要用
#    - autoconf/libtool: protobuf 内部用到
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build git pkg-config \
        libssl-dev autoconf libtool ca-certificates \
        curl gdb \
    && rm -rf /var/lib/apt/lists/*

# 2. 编译并安装 grpc（含 protobuf、abseil 等子模块）到 /opt/grpc
#    --recurse-submodules 一次拉全所有依赖；--depth 1 只拉 HEAD 减体积
ENV GRPC_INSTALL_DIR=/opt/grpc
ENV PATH=$GRPC_INSTALL_DIR/bin:$PATH

RUN git clone --recurse-submodules -b v1.66.1 --depth 1 --shallow-submodules \
        https://github.com/grpc/grpc /tmp/grpc \
    && cmake -S /tmp/grpc -B /tmp/grpc/build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=$GRPC_INSTALL_DIR \
        -DCMAKE_CXX_STANDARD=20 \
        -DgRPC_INSTALL=ON \
        -DgRPC_BUILD_TESTS=OFF \
        -DgRPC_SSL_PROVIDER=package \
        -DgRPC_ABSL_PROVIDER=module \
        -DgRPC_PROTOBUF_PROVIDER=module \
        -DgRPC_RE2_PROVIDER=module \
        -DgRPC_ZLIB_PROVIDER=module \
        -DgRPC_CARES_PROVIDER=module \
    && cmake --build /tmp/grpc/build --target install \
    && rm -rf /tmp/grpc

# 3. 安装调试用工具：grpcurl 调 stream，grpc_health_probe 第 12 课用
RUN curl -sSL https://github.com/fullstorydev/grpcurl/releases/download/v1.9.1/grpcurl_1.9.1_linux_x86_64.tar.gz \
        | tar -xz -C /usr/local/bin grpcurl \
    && curl -sSL -o /usr/local/bin/grpc_health_probe \
        https://github.com/grpc-ecosystem/grpc-health-probe/releases/download/v0.4.24/grpc_health_probe-linux-amd64 \
    && chmod +x /usr/local/bin/grpc_health_probe

# 4. CMAKE_PREFIX_PATH 让所有 lesson 的 find_package(gRPC) 自动定位
ENV CMAKE_PREFIX_PATH=$GRPC_INSTALL_DIR

WORKDIR /workspace
CMD ["/bin/bash"]
