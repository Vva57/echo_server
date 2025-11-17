#pragma once

#include <stdint.h>

constexpr int kDefaultBacklog = 10;
constexpr uint16_t kDefaultPort = 8000;

struct sockaddr_in;
class Logger;
class Socket
{
public:
    Socket(int socket_fd);
    ~Socket();

    int fd() const;

    static int createSocket(int domain, int type);

    bool bindAddress(int protocal_family, uint16_t port = kDefaultPort);

    bool listen(int backlog = kDefaultBacklog);

    int accept(sockaddr_in& address);

private: 
    Logger& logger_;
    const int socket_fd_;
};