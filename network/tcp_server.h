#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <unordered_map>

#include "tcp_connection.h"
#include "memory.h"

using TcpConnectionPtr = std::shared_ptr<TcpConnection>;
using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;

// 监听socket的可读（新连接）事件，accept后创建TcpConnection并保存至tcp_connection_map_。
class EventLoop;
class TcpServer
{
public:
    TcpServer(EventLoop* event_loop);
    ~TcpServer();

    /**
     * @brief init 创建监听socket并监听指定端口，并将其注册至内核epoll对象
     * @return
     * @attention 调用start()前需调用init()
     */
    bool init();

    void start();

    void stop();

    void setReceiveCallback(TcpConnection::ReceiveCallback receive_callback);

private:
    void connectCallback();

    void handleMessage(TcpConnectionPtr connection);

    void addConnection(int conn_fd, const sockaddr_in& address);

    void removeConnection(const std::string& peer_address);

    void clearConnections();

    void printConnections() const;

private:
    EventLoop* event_loop_;
    Logger& logger_;

    bool available_ { false };

    std::unique_ptr<Socket> listen_socket_;
    std::unique_ptr<Channel> listen_channel_;

    TcpConnection::ReceiveCallback custom_receive_callback_;

    ConnectionMap tcp_connection_map_; // <peer_address, tcp_connection_ptr>
};

#endif // TCP_SERVER_H
