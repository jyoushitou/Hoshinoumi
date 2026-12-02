cmake_minimum_required(VERSION 3.20)

project(rec_gateway VERSION 26.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CommonNet：vcpkg jyoushitou-commonnet（1.1.0+）
find_package(jyoushitou-commonnet CONFIG REQUIRED)

# HS256 JWT 直接使用 OpenSSL HMAC
find_package(OpenSSL REQUIRED)
find_package(Protobuf CONFIG REQUIRED)

add_executable(rec_gateway
    main.cpp
    src/config.cpp
    src/router.cpp
    src/backend.cpp
    src/auth.cpp
    src/rate_limit.cpp
    src/api_contract.cpp
    src/proto_server.cpp
    src/proto/nao/v1/internal_v2.pb.cc
    src/proto/nao/v1/client_v1.pb.cc
)

target_include_directories(rec_gateway PRIVATE src src/proto)

target_link_libraries(rec_gateway PRIVATE
    jyoushitou::Net::HttpServer
    jyoushitou::Net::HttpClient
    OpenSSL::Crypto
    protobuf::libprotobuf
)

# CommonNet 的 Windows 实现用了 AcceptEx / GetAcceptExSockaddrs
if(WIN32)
    target_link_libraries(rec_gateway PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(rec_gateway PRIVATE /utf-8 /W4)
else()
    target_compile_options(rec_gateway PRIVATE -Wall -Wextra)
endif()

install(TARGETS rec_gateway RUNTIME DESTINATION bin)





