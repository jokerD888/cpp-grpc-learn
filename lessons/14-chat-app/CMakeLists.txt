grpc_generate_cpp(chat14_proto ${CMAKE_CURRENT_SOURCE_DIR}/chat.proto)

add_executable(14-chat-app_server server.cc)
target_link_libraries(14-chat-app_server PRIVATE chat14_proto)

add_executable(14-chat-app_client client.cc)
target_link_libraries(14-chat-app_client PRIVATE chat14_proto)

# 都用了 std::thread
find_package(Threads REQUIRED)
target_link_libraries(14-chat-app_server PRIVATE Threads::Threads)
target_link_libraries(14-chat-app_client PRIVATE Threads::Threads)
