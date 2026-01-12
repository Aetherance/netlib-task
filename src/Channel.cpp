#include "Channel.h"
#include "EventLoop.h"
#include <poll.h>

namespace netlib {

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = POLLIN | POLLPRI;
const int Channel::kWriteEvent = POLLOUT;

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop),
      fd_(fd),
      events_(0),
      revents_(0),
      index_(-1),
      eventHandling_(false),
      addedToLoop_(false) {
}

Channel::~Channel() {
}

void Channel::handleEvent(int receiveTime) {
    // TODO: 根据 revents_ 调用相应的回调
    // 提示：处理 POLLHUP, POLLERR, POLLIN, POLLOUT 等事件
}

void Channel::update() {
    // TODO: 调用 loop_->updateChannel(this)
}

void Channel::remove() {
    // TODO: 从 EventLoop 移除
}

} // namespace netlib
