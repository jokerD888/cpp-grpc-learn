grpc_generate_cpp(biz_proto ${CMAKE_CURRENT_SOURCE_DIR}/biz.proto)

add_executable(12-health-reflection_server server.cc)
# 注意：reflection 是单独的库
target_link_libraries(12-health-reflection_server
    PRIVATE biz_proto gRPC::grpc++_reflection)

# 这一课没有自己的 client.cc——客户端就是命令行工具 grpcurl / grpc_health_probe
# lesson.sh 看不到 _client，会以为缺产物。给个空 client 让脚本满意。
add_executable(12-health-reflection_client placeholder_client.cc)
target_link_libraries(12-health-reflection_client PRIVATE biz_proto)
