#include "socket.h"

#include "unistd.h"
#include "sys/socket.h"
#include <netinet/in.h>
#include <string.h>
#include <sstream>

#include "log/logger.h"

Socket::Socket(int socket_fd)
    : logger_(Logger::getInstance()),
    socket_fd_(socket_fd)
{}

Socket::~Socket()
{
    if (socket_fd_ > -1) {
        ::close(socket_fd_);
    }
}

int Socket::fd() const
{
    return socket_fd_;
}

int Socket::createSocket(int domain, int type)
{
    return ::socket(domain, type, 0);
}

bool Socket::bindAddress(int protocal_family, uint16_t port)
{
    if (socket_fd_ < 0) {
        return false;
    }

    // socket internet family，IPv4地址，IPv6地址类型为sockaddr_in6
    sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = protocal_family; // 地址族
    server_addr.sin_addr.s_addr = INADDR_ANY; // 绑定至本机所有可用网卡的IP地址
    server_addr.sin_port = htons(port); // 将端口号由主机字节序转换为网络字节序，host to network short

    if (::bind(socket_fd_, (const sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        logger_.log(LogLevel::kError, "The bind() call failed");
        return false;
    }

    std::stringstream ss;
    ss << "Bind address to socket fd " << socket_fd_;
    logger_.log(LogLevel::kInfo, ss.str());
    return true;
}

bool Socket::listen(int backlog)
{
    if (socket_fd_ < 0) {
        return false;
    }

    // 需包含::，否则默认调用自身
    if (::listen(socket_fd_, backlog) == -1) {
        logger_.log(LogLevel::kError, "The listen() call failed");
        return false;
    }

    std::stringstream ss;
    ss << "Listening on socket fd " << socket_fd_;
    logger_.log(LogLevel::kInfo, ss.str());
    return true;
}

int Socket::accept(sockaddr_in &address)
{
    socklen_t len = sizeof(address);
    return ::accept(socket_fd_, (sockaddr*)&address, &len);
}
