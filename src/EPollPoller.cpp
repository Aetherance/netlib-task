#include "EPollPoller.h"
#include "Channel.h"
#include <sys/epoll.h>
#include <unistd.h>
#include <cstring>

namespace netlib {

EPollPoller::EPollPoller(EventLoop* loop)
    : Poller(loop),
      epollfd_(::epoll_create1(EPOLL_CLOEXEC)),
      events_(kInitEventListSize) {
    // TODO: 检查 epollfd_ 是否创建成功（< 0 表示失败）
    // 提示：可以使用 assert(epollfd_ >= 0) 或打印错误信息
}

EPollPoller::~EPollPoller() {
    ::close(epollfd_);
}

int EPollPoller::poll(int timeoutMs, ChannelList* activeChannels) {
    // TODO: 调用 epoll_wait 等待事件
    // TODO: 遍历返回的 events，填充 activeChannels
    // 提示：epoll_wait(epollfd_, &*events_.begin(), events_.size(), timeoutMs)
    return 0;
}

void EPollPoller::updateChannel(Channel* channel) {
    // TODO: 根据 Channel 的状态（index）决定是 ADD/MOD/DEL
    // 提示：kNew(-1), kAdded(1), kDeleted(2)
}

void EPollPoller::removeChannel(Channel* channel) {
    // TODO: 从 channels_ 中删除，必要时调用 epoll_ctl DEL
}

void EPollPoller::update(int operation, Channel* channel) {
    // TODO: 调用 epoll_ctl
    // 提示：构造 epoll_event，设置 events 和 data.ptr
}

void EPollPoller::fillActiveChannels(int numEvents, ChannelList* activeChannels) const {
    // TODO: 将活跃的 Channel 加入 activeChannels
    // 提示：从 events_[i].data.ptr 获取 Channel 指针
}

} // namespace netlib
