#ifndef NETLIB_EPOLLPOLLER_H
#define NETLIB_EPOLLPOLLER_H

#include "Poller.h"
#include <vector>

struct epoll_event;

namespace netlib {

class EPollPoller : public Poller {
public:
    EPollPoller(EventLoop* loop);
    ~EPollPoller() override;

    int poll(int timeoutMs, ChannelList* activeChannels) override;
    void updateChannel(Channel* channel) override;
    void removeChannel(Channel* channel) override;

private:
    static const int kInitEventListSize = 16;

    void fillActiveChannels(int numEvents, ChannelList* activeChannels) const;
    void update(int operation, Channel* channel);

    using EventList = std::vector<struct epoll_event>;

    int epollfd_;
    EventList events_;
};

} // namespace netlib

#endif // NETLIB_EPOLLPOLLER_H
