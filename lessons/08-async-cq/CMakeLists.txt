grpc_generate_cpp(echo_proto ${CMAKE_CURRENT_SOURCE_DIR}/echo.proto)

add_executable(08-async-cq_server server.cc)
target_link_libraries(08-async-cq_server PRIVATE echo_proto)

add_executable(08-async-cq_client client.cc)
target_link_libraries(08-async-cq_client PRIVATE echo_proto)
