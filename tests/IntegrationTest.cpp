#include "EventLoop.h"
#include "Channel.h"
#include "Buffer.h"
#include <gtest/gtest.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <chrono>
#include <atomic>

using namespace netlib;

// ==================== 集成测试 ====================
// 测试多个模块协同工作

class IntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

// 测试1: EventLoop + Buffer 集成
TEST_F(IntegrationTest, EventLoopWithBuffer) {
    EventLoop loop;
    Buffer buffer;
    
    int counter = 0;
    
    // 在事件循环中操作Buffer
    loop.runInLoop([&]() {
        buffer.append("test1");
        counter++;
    });
    
    loop.queueInLoop([&]() {
        buffer.append("test2");
        counter++;
    });
    
    loop.queueInLoop([&]() {
        std::string data = buffer.retrieveAll();
        EXPECT_EQ(data, "test1test2");
        counter++;
        loop.quit();
    });
    
    std::thread t([&]() {
        loop.loop();
    });
    
    t.join();
    
    EXPECT_EQ(counter, 3) << "[FAIL] All callbacks should be executed (expected 3, got " << counter << ")";
}

// 测试2: EventLoop + Channel + Buffer 完整流程
TEST_F(IntegrationTest, FullWorkflow) {
    EventLoop loop;
    Buffer inputBuffer;
    Buffer outputBuffer;
    
    // 创建 socketpair 用于测试
    int sockets[2];
    ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, sockets), 0);
    
    Channel readChannel(&loop, sockets[0]);
    int messageCount = 0;
    
    readChannel.setReadCallback([&](int) {
        char buf[1024];
        ssize_t n = ::read(sockets[0], buf, sizeof buf);
        if (n > 0) {
            inputBuffer.append(buf, n);
            messageCount++;
            
            std::string msg = inputBuffer.retrieveAll();
            EXPECT_FALSE(msg.empty());
            
            if (messageCount >= 3) {
                loop.quit();
            }
        }
    });
    
    readChannel.enableReading();
    
    // 在另一个线程中运行事件循环
    std::thread loopThread([&]() {
        loop.loop();
    });
    
    // 主线程发送数据
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    const char* messages[] = {"Hello", "World", "!"};
    for (int i = 0; i < 3; ++i) {
        ::write(sockets[1], messages[i], strlen(messages[i]));
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    
    loopThread.join();
    
    EXPECT_EQ(messageCount, 3) << "[FAIL] Should receive 3 messages (got " << messageCount << ")";
    
    ::close(sockets[0]);
    ::close(sockets[1]);
}

// 测试3: 多线程压力测试
TEST_F(IntegrationTest, MultiThreadStress) {
    EventLoop loop;
    std::atomic<int> counter{0};
    const int totalTasks = 10000;
    
    std::thread loopThread([&]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 从多个线程提交任务
    std::vector<std::thread> threads;
    const int numThreads = 4;
    const int tasksPerThread = totalTasks / numThreads;
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&, tasksPerThread]() {
            for (int i = 0; i < tasksPerThread; ++i) {
                loop.queueInLoop([&]() {
                    counter++;
                });
            }
        });
    }
    
    // 等待所有线程完成提交
    for (auto& t : threads) {
        t.join();
    }
    
    // 等待所有任务执行完毕
    while (counter.load() < totalTasks) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), totalTasks) 
        << "[FAIL] All " << totalTasks << " tasks should be executed (got " << counter.load() << ")";
}

// 测试4: 定时器 + 回调 + Buffer 组合
TEST_F(IntegrationTest, TimerWithBufferCallbacks) {
    EventLoop loop;
    Buffer logBuffer;
    
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    ASSERT_GT(timerfd, 0);
    
    Channel timerChannel(&loop, timerfd);
    int tickCount = 0;
    
    timerChannel.setReadCallback([&](int) {
        uint64_t exp;
        ::read(timerfd, &exp, sizeof exp);
        
        tickCount++;
        logBuffer.append("tick" + std::to_string(tickCount) + ",");
        
        if (tickCount >= 5) {
            loop.quit();
        }
    });
    
    // 设置周期性定时器 (50ms)
    struct itimerspec spec;
    memset(&spec, 0, sizeof spec);
    spec.it_value.tv_nsec = 50000000;    // 初始 50ms
    spec.it_interval.tv_nsec = 50000000; // 周期 50ms
    ::timerfd_settime(timerfd, 0, &spec, nullptr);
    
    timerChannel.enableReading();
    
    std::thread t([&]() {
        loop.loop();
    });
    
    t.join();
    
    EXPECT_EQ(tickCount, 5) << "[FAIL] Timer should trigger 5 times (got " << tickCount << ")";
    
    std::string log = logBuffer.retrieveAll();
    EXPECT_EQ(log, "tick1,tick2,tick3,tick4,tick5,") 
        << "[FAIL] Log content mismatch (expected 'tick1,tick2,tick3,tick4,tick5,', got '" << log << "')";
    
    ::close(timerfd);
}

// 测试5: 性能基准测试
TEST_F(IntegrationTest, PerformanceBenchmark) {
    EventLoop loop;
    std::atomic<int> taskCount{0};
    const int iterations = 100000;
    
    std::thread loopThread([&]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 提交大量任务
    for (int i = 0; i < iterations; ++i) {
        loop.queueInLoop([&]() {
            taskCount++;
        });
    }
    
    // 等待完成
    while (taskCount.load() < iterations) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(taskCount.load(), iterations);
    
    double opsPerSecond = iterations * 1000.0 / duration.count();
    std::cout << "\n性能测试结果:\n"
              << "  总任务数: " << iterations << "\n"
              << "  总耗时: " << duration.count() << " ms\n"
              << "  吞吐量: " << static_cast<int>(opsPerSecond) << " ops/s\n";
    
    // 性能期望：至少 50000 ops/s
    EXPECT_GT(opsPerSecond, 50000) 
        << "性能不达标，需要优化实现";
}
