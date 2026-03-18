cmake_minimum_required(VERSION 3.10)
project(FileTransfer VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

find_package(OpenSSL REQUIRED)
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${OPENSSL_INCLUDE_DIR})

add_library(filetransfer_common STATIC
    src/common/network.cpp
    src/common/protocol.cpp
    src/common/checksum.cpp
    src/common/file_handler.cpp
)

add_executable(ft_server
    src/server/main.cpp
)

add_executable(ft_client
    src/client/main.cpp
)

target_link_libraries(filetransfer_common ${OPENSSL_LIBRARIES})

if(WIN32)
    target_link_libraries(filetransfer_common ws2_32)
endif()

target_link_libraries(ft_server filetransfer_common)
target_link_libraries(ft_client filetransfer_common)

enable_testing()
add_subdirectory(tests)
