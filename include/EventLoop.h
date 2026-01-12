#ifndef NETLIB_EVENTLOOP_H
#define NETLIB_EVENTLOOP_H

#include <functional>
#include <vector>
#include <mutex>
#include <atomic>
#include <memory>

namespace netlib {

class Channel;
class Poller;

class EventLoop {
public:
    using Functor = std::function<void()>;

    EventLoop();
    ~EventLoop();

    void loop();
    void quit();
    void runInLoop(Functor cb);
    void queueInLoop(Functor cb);
    
    bool isInLoopThread() const;
    void assertInLoopThread() const;
    bool isLooping() const { return looping_; }

    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);
    bool hasChannel(Channel* channel);

    static int64_t now();

private:
    void abortNotInLoopThread() const;
    void handleRead();
    void doPendingFunctors();
    void wakeup();

    using ChannelList = std::vector<Channel*>;

    std::atomic<bool> looping_;
    std::atomic<bool> quit_;
    std::atomic<bool> eventHandling_;
    std::atomic<bool> callingPendingFunctors_;
    
    const pid_t threadId_;
    int64_t iteration_;
    
    std::unique_ptr<Poller> poller_;
    int wakeupFd_;
    std::unique_ptr<Channel> wakeupChannel_;
    
    ChannelList activeChannels_;
    Channel* currentActiveChannel_;
    
    std::mutex mutex_;
    std::vector<Functor> pendingFunctors_;
};

} // namespace netlib

#endif // NETLIB_EVENTLOOP_H
