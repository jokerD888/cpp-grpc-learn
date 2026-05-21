grpc_generate_cpp(lb_proto ${CMAKE_CURRENT_SOURCE_DIR}/svc.proto)

add_executable(13-keepalive-retry-lb_server server.cc)
target_link_libraries(13-keepalive-retry-lb_server PRIVATE lb_proto)

add_executable(13-keepalive-retry-lb_client client.cc)
target_link_libraries(13-keepalive-retry-lb_client PRIVATE lb_proto)
