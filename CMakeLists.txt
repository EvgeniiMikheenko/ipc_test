cmake_minimum_required(VERSION 3.25)
project(IPCExample CXX)

option(SOCKET_PATH "Default path to UDS" "/tmp/ipc_socket")
add_compile_definitions(SOCKET_PATH=\"${SOCKET_PATH}\")

if(${SOCKET_PATH} STREQUAL "OFF") 
  set(SOCKET_PATH "/tmp/ipc_socket")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(app_client app_client.cpp)
add_executable(app_server app_server.cpp)

find_package(Threads REQUIRED)
target_link_libraries(app_server PRIVATE Threads::Threads)
