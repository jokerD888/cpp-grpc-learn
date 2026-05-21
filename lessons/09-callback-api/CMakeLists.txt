grpc_generate_cpp(echo_proto ${CMAKE_CURRENT_SOURCE_DIR}/echo.proto)

add_executable(09-callback-api_server server.cc)
target_link_libraries(09-callback-api_server PRIVATE echo_proto)

add_executable(09-callback-api_client client.cc)
target_link_libraries(09-callback-api_client PRIVATE echo_proto)
