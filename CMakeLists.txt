cmake_minimum_required(VERSION 3.21)
project(chat-server CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(chat_server src/main.cpp src/Socket.cpp src/Client.cpp)

target_compile_options(chat_server PRIVATE -Wall -Wextra) #show all warnings