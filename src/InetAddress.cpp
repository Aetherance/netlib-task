#include "InetAddress.h"
#include <cstring>
#include <arpa/inet.h>

namespace netlib {

InetAddress::InetAddress(uint16_t port, bool loopbackOnly) {
    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    // TODO: 设置 sin_addr 和 sin_port
    // 提示：htonl(INADDR_ANY 或 INADDR_LOOPBACK), htons(port)
}

InetAddress::InetAddress(const std::string& ip, uint16_t port) {
    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    // TODO: 使用 inet_pton 转换 IP 地址
}

std::string InetAddress::toIp() const {
    char buf[64] = "";
    // TODO: 使用 inet_ntop 转换为字符串
    return buf;
}

std::string InetAddress::toIpPort() const {
    // TODO: 返回 "IP:Port" 格式
    return "";
}

uint16_t InetAddress::toPort() const {
    return ntohs(addr_.sin_port);
}

} // namespace netlib
