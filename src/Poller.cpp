#include "Poller.h"
#include "Channel.h"

namespace netlib {

Poller::Poller(EventLoop* loop) : ownerLoop_(loop) {
}

Poller::~Poller() = default;

bool Poller::hasChannel(Channel* channel) const {
    // TODO
    return false;
}

void Poller::assertInLoopThread() const {
}

} // namespace netlib
