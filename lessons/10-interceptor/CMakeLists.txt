grpc_generate_cpp(svc_proto ${CMAKE_CURRENT_SOURCE_DIR}/svc.proto)

add_executable(10-interceptor_server server.cc)
target_link_libraries(10-interceptor_server PRIVATE svc_proto)

add_executable(10-interceptor_client client.cc)
target_link_libraries(10-interceptor_client PRIVATE svc_proto)
