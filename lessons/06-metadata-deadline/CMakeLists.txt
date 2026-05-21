grpc_generate_cpp(auth_proto ${CMAKE_CURRENT_SOURCE_DIR}/auth.proto)

add_executable(06-metadata-deadline_server server.cc)
target_link_libraries(06-metadata-deadline_server PRIVATE auth_proto)

add_executable(06-metadata-deadline_client client.cc)
target_link_libraries(06-metadata-deadline_client PRIVATE auth_proto)
