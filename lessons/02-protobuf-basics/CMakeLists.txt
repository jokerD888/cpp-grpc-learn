# 第 02 课没有 server/client，只编一个 demo 二进制
grpc_generate_cpp(types_proto ${CMAKE_CURRENT_SOURCE_DIR}/types.proto)

add_executable(02-protobuf-basics_demo demo.cc)
target_link_libraries(02-protobuf-basics_demo PRIVATE types_proto)

# 给 lesson.sh 一个能找到的 server 名（这一课不需要 server/client，留空 stub）
# 改 lesson.sh 让它支持纯 demo 课
