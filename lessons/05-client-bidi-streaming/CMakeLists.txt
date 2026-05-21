grpc_generate_cpp(chat_proto ${CMAKE_CURRENT_SOURCE_DIR}/chat.proto)

add_executable(05-client-bidi-streaming_server server.cc)
target_link_libraries(05-client-bidi-streaming_server PRIVATE chat_proto)

add_executable(05-client-bidi-streaming_client client.cc)
target_link_libraries(05-client-bidi-streaming_client PRIVATE chat_proto)

# bidi client 用了 std::thread，链上 pthread
find_package(Threads REQUIRED)
target_link_libraries(05-client-bidi-streaming_client PRIVATE Threads::Threads)
