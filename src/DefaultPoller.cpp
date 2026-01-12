#include "Poller.h"
#include "EPollPoller.h"

namespace netlib {

Poller* Poller::newDefaultPoller(EventLoop* loop) {
    // 返回 EPollPoller 实例
    return new EPollPoller(loop);
}

} // namespace netlib
