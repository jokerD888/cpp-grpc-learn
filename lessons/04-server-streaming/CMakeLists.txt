grpc_generate_cpp(feed_proto ${CMAKE_CURRENT_SOURCE_DIR}/feed.proto)

add_executable(04-server-streaming_server server.cc)
target_link_libraries(04-server-streaming_server PRIVATE feed_proto)

add_executable(04-server-streaming_client client.cc)
target_link_libraries(04-server-streaming_client PRIVATE feed_proto)
