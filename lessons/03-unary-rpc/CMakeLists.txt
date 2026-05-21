grpc_generate_cpp(calc_proto ${CMAKE_CURRENT_SOURCE_DIR}/calc.proto)

add_executable(03-unary-rpc_server server.cc)
target_link_libraries(03-unary-rpc_server PRIVATE calc_proto)

add_executable(03-unary-rpc_client client.cc)
target_link_libraries(03-unary-rpc_client PRIVATE calc_proto)
