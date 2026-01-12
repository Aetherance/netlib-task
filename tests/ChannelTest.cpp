#include "Channel.h"
#include "EventLoop.h"
#include <gtest/gtest.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <chrono>
#include <thread>

using namespace netlib;

// ==================== Channel 和 EventLoop 集成测试 ====================

class ChannelTest : public ::testing::Test {
protected:
    void SetUp() override {
        loop_ = std::make_unique<EventLoop>();
    }

    void TearDown() override {
        loop_.reset();
    }

    std::unique_ptr<EventLoop> loop_;
};

// 测试1: Channel 基本创建
TEST_F(ChannelTest, BasicCreation) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    ASSERT_GT(timerfd, 0);
    
    Channel channel(loop_.get(), timerfd);
    EXPECT_EQ(channel.fd(), timerfd);
    EXPECT_TRUE(channel.isNoneEvent());
    
    ::close(timerfd);
}

// 测试2: 启用/禁用事件
TEST_F(ChannelTest, EnableDisableEvents) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    Channel channel(loop_.get(), timerfd);
    
    EXPECT_TRUE(channel.isNoneEvent());
    EXPECT_FALSE(channel.isReading());
    EXPECT_FALSE(channel.isWriting());
    
    channel.enableReading();
    EXPECT_TRUE(channel.isReading());
    EXPECT_FALSE(channel.isNoneEvent());
    
    channel.enableWriting();
    EXPECT_TRUE(channel.isWriting());
    
    channel.disableReading();
    EXPECT_FALSE(channel.isReading());
    EXPECT_TRUE(channel.isWriting());
    
    channel.disableAll();
    EXPECT_TRUE(channel.isNoneEvent());
    
    ::close(timerfd);
}

// 测试3: 事件回调设置
TEST_F(ChannelTest, CallbackSetting) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    Channel channel(loop_.get(), timerfd);
    
    bool readCalled = false;
    bool writeCalled = false;
    bool closeCalled = false;
    bool errorCalled = false;
    
    channel.setReadCallback([&](int) { readCalled = true; });
    channel.setWriteCallback([&]() { writeCalled = true; });
    channel.setCloseCallback([&]() { closeCalled = true; });
    channel.setErrorCallback([&]() { errorCalled = true; });
    
    // 回调已设置，但还未调用
    EXPECT_FALSE(readCalled);
    EXPECT_FALSE(writeCalled);
    EXPECT_FALSE(closeCalled);
    EXPECT_FALSE(errorCalled);
    
    ::close(timerfd);
}

// 测试4: EventLoop 更新 Channel
TEST_F(ChannelTest, UpdateChannel) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    Channel channel(loop_.get(), timerfd);
    
    // Enable read event should update to EventLoop
    channel.enableReading();
    
    // 验证 EventLoop 是否有这个 Channel
    EXPECT_TRUE(loop_->hasChannel(&channel));
    
    ::close(timerfd);
}

// 测试5: timerfd 超时事件
TEST_F(ChannelTest, TimerfdTimeout) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    Channel channel(loop_.get(), timerfd);
    
    bool timeout = false;
    channel.setReadCallback([&](int) {
        timeout = true;
        loop_->quit();
    });
    
    // 设置 100ms 超时
    struct itimerspec spec;
    memset(&spec, 0, sizeof spec);
    spec.it_value.tv_nsec = 100000000; // 100ms
    ::timerfd_settime(timerfd, 0, &spec, nullptr);
    
    channel.enableReading();
    
    // 运行事件循环
    std::thread t([this]() {
        loop_->loop();
    });
    
    t.join();
    
    EXPECT_TRUE(timeout) << "[FAIL] Timer should trigger read event";
    
    ::close(timerfd);
}

// 测试6: 多个 Channel
TEST_F(ChannelTest, MultipleChannels) {
    int timerfd1 = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    int timerfd2 = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    
    Channel channel1(loop_.get(), timerfd1);
    Channel channel2(loop_.get(), timerfd2);
    
    int count1 = 0, count2 = 0;
    
    channel1.setReadCallback([&](int) {
        count1++;
        if (count1 + count2 >= 2) loop_->quit();
    });
    
    channel2.setReadCallback([&](int) {
        count2++;
        if (count1 + count2 >= 2) loop_->quit();
    });
    
    // 设置不同的超时时间
    struct itimerspec spec1, spec2;
    memset(&spec1, 0, sizeof spec1);
    memset(&spec2, 0, sizeof spec2);
    spec1.it_value.tv_nsec = 100000000; // 100ms
    spec2.it_value.tv_nsec = 150000000; // 150ms
    
    ::timerfd_settime(timerfd1, 0, &spec1, nullptr);
    ::timerfd_settime(timerfd2, 0, &spec2, nullptr);
    
    channel1.enableReading();
    channel2.enableReading();
    
    std::thread t([this]() {
        loop_->loop();
    });
    
    t.join();
    
    EXPECT_EQ(count1, 1) << "[FAIL] Timer1 should trigger once";
    EXPECT_EQ(count2, 1) << "[FAIL] Timer2 should trigger once";
    
    ::close(timerfd1);
    ::close(timerfd2);
}

// 测试7: Channel 的移除
TEST_F(ChannelTest, RemoveChannel) {
    int timerfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    Channel channel(loop_.get(), timerfd);
    
    channel.enableReading();
    EXPECT_TRUE(loop_->hasChannel(&channel));
    
    channel.disableAll();
    channel.remove();
    EXPECT_FALSE(loop_->hasChannel(&channel));
    
    ::close(timerfd);
}
