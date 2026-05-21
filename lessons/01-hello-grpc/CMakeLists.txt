# 第 01 课的 CMakeLists：用顶层提供的 grpc_generate_cpp 宏，2 行搞定 .proto 生成
# 然后分别构建 server 和 client 两个可执行文件。

# 1. 把本目录的 hello.proto 编成一个静态库 hello_proto
grpc_generate_cpp(hello_proto ${CMAKE_CURRENT_SOURCE_DIR}/hello.proto)

# 2. server。约定可执行名 = <目录名>_server，scripts/lesson.sh 据此查找
add_executable(01-hello-grpc_server server.cc)
target_link_libraries(01-hello-grpc_server PRIVATE hello_proto)

# 3. client
add_executable(01-hello-grpc_client client.cc)
target_link_libraries(01-hello-grpc_client PRIVATE hello_proto)
