cmake_minimum_required(VERSION 3.31)
project(file_transfer C)

set(CMAKE_C_STANDARD 11)

# 服务端 target
add_executable(server main.c)

# 客户端 target
add_executable(client client.c)