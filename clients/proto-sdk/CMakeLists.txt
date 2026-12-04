cmake_minimum_required(VERSION 3.20)
project(nao-proto-sdk LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Protobuf CONFIG REQUIRED)
find_package(jyoushitou-commonnet CONFIG REQUIRED)
set_property(TARGET jyoushitou::Net::Core APPEND PROPERTY INTERFACE_LINK_LIBRARIES "ws2_32;mswsock")
add_library(nao_proto_sdk INTERFACE)
target_include_directories(nao_proto_sdk INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/proto)
target_link_libraries(nao_proto_sdk INTERFACE
    protobuf::libprotobuf
    jyoushitou::Net::Client
    ws2_32 mswsock)
add_executable(nao-proto-sdk-smoke tests/smoke.cpp src/proto/nao/v1/client_v1.pb.cc)
target_link_libraries(nao-proto-sdk-smoke PRIVATE nao_proto_sdk)
