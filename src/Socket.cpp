#include "Socket.h"
#include "InetAddress.h"
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/tcp.h>

namespace netlib {

Socket::~Socket() {
    ::close(sockfd_);
}

void Socket::bindAddress(const InetAddress& addr) {
    // TODO: 调用 bind 系统调用
    // 提示：bind(sockfd_, addr.getSockAddr(), sizeof(sockaddr_in))
}

void Socket::listen() {
    // TODO: 调用 listen 系统调用
    // 提示：listen(sockfd_, SOMAXCONN)
}

int Socket::accept(InetAddress* peeraddr) {
    // TODO: 调用 accept4 接受新连接
    // 提示：accept4(sockfd_, ..., SOCK_NONBLOCK | SOCK_CLOEXEC)
    //      并填充 peeraddr
    return -1;
}

void Socket::shutdownWrite() {
    // TODO: 关闭写端
    // 提示：shutdown(sockfd_, SHUT_WR)
}

void Socket::setTcpNoDelay(bool on) {
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof optval);
}

void Socket::setReuseAddr(bool on) {
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof optval);
}

void Socket::setReusePort(bool on) {
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof optval);
}

void Socket::setKeepAlive(bool on) {
    int optval = on ? 1 : 0;
    ::setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof optval);
}

} // namespace netlib
