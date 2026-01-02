cmake_minimum_required(VERSION 3.10)
project(TodoList CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 源文件
set(SOURCES
    src/todo_list.cpp
    src/main.cpp
)

# 可执行文件
add_executable(todolist ${SOURCES})

# C++17 文件系统库需要链接
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_link_libraries(todolist stdc++fs)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_link_libraries(todolist c++fs)
endif()