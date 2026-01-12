#include "EventLoop.h"
#include "Channel.h"
#include "Poller.h"
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/eventfd.h>
#include <cassert>

namespace netlib {

namespace {
pid_t gettid() {
    return static_cast<pid_t>(::syscall(SYS_gettid));
}

thread_local EventLoop* t_loopInThisThread = nullptr;
}

EventLoop::EventLoop()
    : looping_(false),
      quit_(false),
      eventHandling_(false),
      callingPendingFunctors_(false),
      threadId_(gettid()),
      iteration_(0),
      poller_(Poller::newDefaultPoller(this)),
      wakeupFd_(::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)),
      wakeupChannel_(new Channel(this, wakeupFd_)),
      currentActiveChannel_(nullptr) {
    t_loopInThisThread = this;
    // TODO: 设置 wakeupChannel_ 的读回调为 handleRead
    // TODO: 启用 wakeupChannel_ 的读事件
}

EventLoop::~EventLoop() {
    ::close(wakeupFd_);
    t_loopInThisThread = nullptr;
}

void EventLoop::loop() {
    // TODO: 实现事件循环
    // 提示：调用 poller_->poll() 获取活跃 Channel
    //      遍历处理每个 Channel 的事件
    //      调用 doPendingFunctors() 处理回调
}

void EventLoop::quit() {
    quit_ = true;
    if (!isInLoopThread()) {
        wakeup();
    }
}

void EventLoop::runInLoop(Functor cb) {
    // TODO: 如果在当前线程就直接执行，否则加入队列
}

void EventLoop::queueInLoop(Functor cb) {
    // TODO: 加锁，将回调加入队列
    // 提示：需要时调用 wakeup() 唤醒
}

void EventLoop::updateChannel(Channel* channel) {
    // TODO: 调用 poller_->updateChannel(channel)
}

void EventLoop::removeChannel(Channel* channel) {
    // TODO: 调用 poller_->removeChannel(channel)
}

bool EventLoop::hasChannel(Channel* channel) {
    return poller_->hasChannel(channel);
}

void EventLoop::wakeup() {
    // TODO: 向 wakeupFd_ 写入数据唤醒 epoll_wait
    // 提示：写入一个 uint64_t 值
}

void EventLoop::handleRead() {
    // TODO: 读取 wakeupFd_ 的数据
}

void EventLoop::doPendingFunctors() {
    // TODO: 使用 swap 技巧执行所有待处理回调
}

bool EventLoop::isInLoopThread() const {
    return threadId_ == gettid();
}

void EventLoop::assertInLoopThread() const {
    if (!isInLoopThread()) {
        abortNotInLoopThread();
    }
}

int64_t EventLoop::now() {
    // TODO: 返回当前时间戳（毫秒）
    // 提示：使用 std::chrono::system_clock::now() 
    // 示例：duration_cast<milliseconds>(now.time_since_epoch()).count()
    return 0;
}

void EventLoop::abortNotInLoopThread() const {
    // TODO: 错误处理
}

} // namespace netlib
