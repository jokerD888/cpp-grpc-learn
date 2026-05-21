grpc_generate_cpp(secret_proto ${CMAKE_CURRENT_SOURCE_DIR}/secret.proto)

add_executable(11-tls-mtls_server server.cc)
target_link_libraries(11-tls-mtls_server PRIVATE secret_proto)

add_executable(11-tls-mtls_client client.cc)
target_link_libraries(11-tls-mtls_client PRIVATE secret_proto)
