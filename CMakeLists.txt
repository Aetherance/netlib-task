cmake_minimum_required(VERSION 3.10)
project(NetLib VERSION 2.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wno-unused-parameter")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

# 设置输出目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 包含目录
include_directories(${PROJECT_SOURCE_DIR}/include)

# 收集源文件
set(NETLIB_SOURCES
    # 基础模块
    src/Buffer.cpp
    src/InetAddress.cpp
    src/Socket.cpp
    
    # 事件模块
    src/Channel.cpp
    src/Poller.cpp
    src/DefaultPoller.cpp
    src/EPollPoller.cpp
    src/EventLoop.cpp
    
    # 连接和服务器模块（骨架）
    # src/Acceptor.cpp
    # src/TcpConnection.cpp
    # src/TcpServer.cpp
    # src/EventLoopThread.cpp
    # src/EventLoopThreadPool.cpp
)

# 创建静态库
add_library(netlib STATIC ${NETLIB_SOURCES})
target_include_directories(netlib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# 链接线程库
find_package(Threads REQUIRED)
target_link_libraries(netlib PUBLIC Threads::Threads)

# 启用测试
option(BUILD_TESTS "Build tests" ON)

if(BUILD_TESTS)
    enable_testing()
    
    # 查找或下载 Google Test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    
    # 测试源文件
    set(TEST_SOURCES
        tests/BufferTest.cpp
        tests/EventLoopTest.cpp
        tests/ChannelTest.cpp
        tests/IntegrationTest.cpp
    )
    
    # 创建测试可执行文件
    add_executable(run_tests ${TEST_SOURCES})
    target_link_libraries(run_tests 
        netlib
        gtest
        gtest_main
    )
    
    # 添加测试
    include(GoogleTest)
    gtest_discover_tests(run_tests)
endif()

# 示例程序（可选）
option(BUILD_EXAMPLES "Build examples" OFF)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# 打印配置信息
message(STATUS "")
message(STATUS "========== NetLib 高级测试框架配置 ==========")
message(STATUS "版本: ${PROJECT_VERSION}")
message(STATUS "构建类型: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ 标准: C++${CMAKE_CXX_STANDARD}")
message(STATUS "编译选项: ${CMAKE_CXX_FLAGS}")
message(STATUS "构建测试: ${BUILD_TESTS}")
message(STATUS "============================================")
message(STATUS "")
message(STATUS "核心模块:")
message(STATUS "  ✓ Buffer - 高性能缓冲区")
message(STATUS "  ✓ EventLoop - 事件循环 (Reactor)")
message(STATUS "  ✓ Channel - 事件分发")
message(STATUS "  ✓ Poller/EPollPoller - IO多路复用")
message(STATUS "  ○ Socket/InetAddress - 网络基础")
message(STATUS "  ○ TcpConnection - TCP连接管理")
message(STATUS "  ○ TcpServer - TCP服务器")
message(STATUS "  ○ EventLoopThreadPool - 线程池")
message(STATUS "")
message(STATUS "难度等级: ⭐⭐⭐⭐⭐ (专业级)")
message(STATUS "预计完成时间: 20-40 小时")
message(STATUS "============================================")
message(STATUS "")
