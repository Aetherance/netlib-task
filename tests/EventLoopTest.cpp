#include "EventLoop.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include <atomic>
#include <vector>

using namespace netlib;

// ==================== EventLoop 测试用例 ====================
// 这些测试用例用于验证你的 EventLoop 实现是否正确

class EventLoopTest : public ::testing::Test {
protected:
    void SetUp() override {
    }

    void TearDown() override {
    }
};

// 测试1: 基本创建和销毁
// 验证EventLoop能否正确创建和销毁
TEST_F(EventLoopTest, CreateAndDestroy) {
    EventLoop loop;
    EXPECT_FALSE(loop.isLooping()) 
        << "[FAIL] Newly created EventLoop should not be running";
}

// 测试2: runInLoop同线程立即执行
TEST_F(EventLoopTest, RunInLoopSameThread) {
    EventLoop loop;
    bool executed = false;
    
    loop.runInLoop([&executed]() {
        executed = true;
    });
    
    EXPECT_TRUE(executed) 
        << "[FAIL] runInLoop() in same thread should execute immediately";
}

// 测试3: 事件循环的启动和停止
// 验证loop()和quit()的基本功能
TEST_F(EventLoopTest, LoopAndQuit) {
    EventLoop loop;
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    // 等待事件循环启动
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(loop.isLooping()) 
        << "[FAIL] EventLoop should be running after loop() called";
    
    loop.quit();
    loopThread.join();
    
    EXPECT_FALSE(loop.isLooping()) 
        << "[FAIL] EventLoop should stop after quit()";
}

// 测试4: runInLoop跨线程执行
// 验证从其他线程调用runInLoop时回调能否正确执行
TEST_F(EventLoopTest, RunInLoopCrossThread) {
    EventLoop loop;
    std::atomic<int> counter{0};
    
    std::thread loopThread([&loop, &counter]() {
        // 在事件循环线程中执行一次
        loop.runInLoop([&counter]() {
            counter++;
        });
        loop.loop();
    });
    
    // 等待事件循环启动
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 从主线程提交任务
    loop.runInLoop([&counter]() {
        counter++;
    });
    
    // 等待任务执行
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), 2) 
        << "[FAIL] Both same-thread and cross-thread runInLoop() should execute (expected 2, got " << counter.load() << ")";
}

// 测试5: queueInLoop基本功能
// 验证queueInLoop能否正确将回调加入队列并执行
TEST_F(EventLoopTest, QueueInLoop) {
    EventLoop loop;
    std::atomic<int> counter{0};
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 排队10个任务
    for (int i = 0; i < 10; ++i) {
        loop.queueInLoop([&counter]() {
            counter++;
        });
    }
    
    // 等待所有任务执行
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), 10) 
        << "[FAIL] queueInLoop() should execute all 10 queued callbacks";
}

// 测试6: 回调执行顺序
// 验证回调是否按照提交顺序执行
TEST_F(EventLoopTest, CallbackOrder) {
    EventLoop loop;
    std::vector<int> results;
    std::mutex resultMutex;
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 按顺序提交5个任务
    for (int i = 0; i < 5; ++i) {
        loop.queueInLoop([&results, &resultMutex, i]() {
            std::lock_guard<std::mutex> lock(resultMutex);
            results.push_back(i);
        });
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    loop.quit();
    loopThread.join();
    
    ASSERT_EQ(results.size(), 5) 
        << "[FAIL] Expected 5 callbacks executed, got " << results.size();
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(results[i], i) 
            << "[FAIL] Callback order violated at index " << i 
            << " (expected " << i << ", got " << results[i] << ")";
    }
}

// 测试7: 在回调中quit
// 验证能否在回调中安全地调用quit
TEST_F(EventLoopTest, QuitInCallback) {
    EventLoop loop;
    bool executed = false;
    
    std::thread loopThread([&loop, &executed]() {
        loop.runInLoop([&loop, &executed]() {
            executed = true;
            loop.quit();
        });
        loop.loop();
    });
    
    loopThread.join();
    
    EXPECT_TRUE(executed) 
        << "[FAIL] Callback should execute before quit()";
    EXPECT_FALSE(loop.isLooping()) 
        << "[FAIL] quit() in callback should stop EventLoop correctly";
}

// 测试8: 大量回调任务
// 验证能否正确处理大量回调
TEST_F(EventLoopTest, ManyCallbacks) {
    EventLoop loop;
    std::atomic<int> counter{0};
    const int taskCount = 1000;
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 提交1000个任务
    for (int i = 0; i < taskCount; ++i) {
        loop.queueInLoop([&counter]() {
            counter++;
        });
    }
    
    // 等待所有任务执行完毕
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), taskCount) 
        << "[FAIL] All " << taskCount << " callbacks should be executed";
}

// 测试9: 多线程并发提交任务
// 验证多个线程同时向EventLoop提交任务时的线程安全性
TEST_F(EventLoopTest, ConcurrentSubmit) {
    EventLoop loop;
    std::atomic<int> counter{0};
    const int threadsCount = 5;
    const int tasksPerThread = 100;
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 启动多个线程同时提交任务
    std::vector<std::thread> threads;
    for (int t = 0; t < threadsCount; ++t) {
        threads.emplace_back([&loop, &counter, tasksPerThread]() {
            for (int i = 0; i < tasksPerThread; ++i) {
                loop.queueInLoop([&counter]() {
                    counter++;
                });
            }
        });
    }
    
    // 等待所有提交线程完成
    for (auto& t : threads) {
        t.join();
    }
    
    // 等待所有任务执行完毕
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), threadsCount * tasksPerThread) 
        << "[FAIL] All tasks from " << threadsCount << " threads should be executed";
}

// 测试10: 在回调中提交新回调
// 验证能否在回调执行期间提交新的回调
TEST_F(EventLoopTest, SubmitInCallback) {
    EventLoop loop;
    std::atomic<int> counter{0};
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // 提交一个回调，该回调会再提交新的回调
    loop.queueInLoop([&loop, &counter]() {
        counter++;
        loop.queueInLoop([&counter]() {
            counter++;
        });
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    loop.quit();
    loopThread.join();
    
    EXPECT_EQ(counter.load(), 2) 
        << "[FAIL] Callbacks submitted inside callbacks should also execute";
}

// 测试11: 验证线程所属权
// 验证isInLoopThread()能否正确判断线程
TEST_F(EventLoopTest, ThreadOwnership) {
    EventLoop loop;
    EXPECT_TRUE(loop.isInLoopThread()) 
        << "[FAIL] isInLoopThread() should return true in creator thread";
    
    bool isInLoopFromOtherThread = true;
    std::thread otherThread([&loop, &isInLoopFromOtherThread]() {
        isInLoopFromOtherThread = loop.isInLoopThread();
    });
    otherThread.join();
    
    EXPECT_FALSE(isInLoopFromOtherThread) 
        << "[FAIL] isInLoopThread() should return false in other threads";
}

// 测试12: 快速启动停止
// 验证快速启动和停止事件循环的稳定性
TEST_F(EventLoopTest, QuickStartStop) {
    for (int i = 0; i < 10; ++i) {
        EventLoop loop;
        
        std::thread loopThread([&loop]() {
            loop.loop();
        });
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        loop.quit();
        loopThread.join();
        
        EXPECT_FALSE(loop.isLooping()) 
            << "[FAIL] Quick start-stop #" << i << " failed";
    }
}

// 性能参考测试
TEST_F(EventLoopTest, PerformanceReference) {
    EventLoop loop;
    std::atomic<int> counter{0};
    const int iterations = 10000;
    
    std::thread loopThread([&loop]() {
        loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < iterations; ++i) {
        loop.queueInLoop([&counter]() {
            counter++;
        });
    }
    
    // 等待所有任务完成
    while (counter.load() < iterations) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "完成 " << iterations << " 次回调执行耗时: " 
              << duration.count() << " ms" << std::endl;
    
    loop.quit();
    loopThread.join();
}
