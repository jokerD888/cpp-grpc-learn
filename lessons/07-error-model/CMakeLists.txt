grpc_generate_cpp(order_proto ${CMAKE_CURRENT_SOURCE_DIR}/order.proto)

add_executable(07-error-model_server server.cc)
target_link_libraries(07-error-model_server PRIVATE order_proto)

add_executable(07-error-model_client client.cc)
target_link_libraries(07-error-model_client PRIVATE order_proto)
