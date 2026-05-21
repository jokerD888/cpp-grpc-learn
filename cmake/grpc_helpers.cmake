# cmake/grpc_helpers.cmake
# 各课共用的 .proto → .pb.cc/.grpc.pb.cc 生成宏。
# 抽出来是因为 14 课每课都要重复一遍 protoc 调用，集中后每课 CMakeLists 只剩 2 行。

# 找 protoc 与 grpc_cpp_plugin（Dockerfile 已装到 /opt/grpc/bin，CMAKE_PREFIX_PATH 已配）
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

# protoc 可执行文件路径：Protobuf::protoc 是 imported target
set(PROTOC_EXECUTABLE $<TARGET_FILE:protobuf::protoc>)
set(GRPC_CPP_PLUGIN_EXECUTABLE $<TARGET_FILE:gRPC::grpc_cpp_plugin>)

# 用法：
#   grpc_generate_cpp(<目标库名> <proto文件路径>)
# 会生成一个 INTERFACE 风格的 STATIC 库，链上它就同时拿到 message 和 service 的桩。
function(grpc_generate_cpp TARGET PROTO_FILE)
    get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)
    get_filename_component(PROTO_DIR ${PROTO_FILE} DIRECTORY)
    set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/gen")
    file(MAKE_DIRECTORY ${GEN_DIR})

    set(PB_SRC  "${GEN_DIR}/${PROTO_NAME}.pb.cc")
    set(PB_HDR  "${GEN_DIR}/${PROTO_NAME}.pb.h")
    set(GRPC_SRC "${GEN_DIR}/${PROTO_NAME}.grpc.pb.cc")
    set(GRPC_HDR "${GEN_DIR}/${PROTO_NAME}.grpc.pb.h")

    add_custom_command(
        OUTPUT ${PB_SRC} ${PB_HDR} ${GRPC_SRC} ${GRPC_HDR}
        # 关键 4 个参数：
        # --proto_path: import 解析根
        # --cpp_out:    生成 message 代码
        # --grpc_out:   生成 service 桩
        # --plugin:     告诉 protoc grpc 插件在哪
        COMMAND ${PROTOC_EXECUTABLE}
            --proto_path=${PROTO_DIR}
            --cpp_out=${GEN_DIR}
            --grpc_out=${GEN_DIR}
            --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN_EXECUTABLE}
            ${PROTO_FILE}
        DEPENDS ${PROTO_FILE}
        COMMENT "protoc ${PROTO_NAME}.proto"
        VERBATIM
    )

    add_library(${TARGET} STATIC ${PB_SRC} ${GRPC_SRC})
    target_include_directories(${TARGET} PUBLIC ${GEN_DIR})
    # 链上 grpc++ 与 protobuf，使用方一句 target_link_libraries 就够了
    target_link_libraries(${TARGET} PUBLIC gRPC::grpc++ protobuf::libprotobuf)
endfunction()
