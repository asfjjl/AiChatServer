#设置Cmake最小版本
cmake_minimum_required(VERSION 3.10)

#项目名称
project(AIChatServer)

#设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#设置构建类型Debug
set(CMAKE_BUILD_TYPE Debug)

#添加可执行文件
add_executable(AIChatServer main.cpp ChatServer.cpp)

#设置输出目录
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_SOURCE_DIR}/build)

#查找依赖库
find_package(OpenSSL REQUIRED)

# 定义宏CPPHTTPLIB_OPENSSL_SUPPORT来启用OpenSSL支持
target_compile_definitions(AIChatServer PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)

# 添加系统头文件搜索路径
#include_directories(/usr/local/include)

#设置静态库的目录
link_directories(/usr/local/lib)

#链接库
target_link_libraries(AIChatServer 
    ai_chat_sdk
    jsoncpp
    fmt
    spdlog 
    OpenSSL::SSL 
    OpenSSL::Crypto 
    sqlite3 
    gflags
     )