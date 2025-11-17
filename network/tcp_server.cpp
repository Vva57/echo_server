#include "tcp_server.h"

#include <sstream>
#include <sys/epoll.h>
#include <vector>

#include "log/logger.h"
#include "socket.h"
#include "channel.h"
#include "eventloop.h"

TcpServer::TcpServer(EventLoop *event_loop)
    : event_loop_(event_loop),
    logger_(Logger::getInstance())
{

}

TcpServer::~TcpServer()
{
    stop();
}

bool TcpServer::init()
{
    int socket_fd = Socket::createSocket(AF_INET, SOCK_STREAM);
    if (socket_fd == -1) {
        logger_.log(LogLevel::kError, "The createSocket() call failed");
    }

    std::stringstream ss;
    ss << "Create listen socket fd " << socket_fd;
    logger_.log(LogLevel::kInfo, ss.str());

    listen_socket_ = std::make_unique<Socket>(socket_fd);
    listen_socket_->bindAddress(AF_INET);
    listen_socket_->listen();

    listen_channel_ = std::make_unique<Channel>(event_loop_, socket_fd);
    listen_channel_->setEvents(EPOLLIN);
    listen_channel_->setReadCallback(std::bind(&TcpServer::connectCallback, this));

    logger_.log(LogLevel::kInfo, "The TcpServer::init() call succeed");

    available_ = true;

    return true;
}

void TcpServer::start()
{
    if (!available_) {
        logger_.log(LogLevel::kWarning, "Init TcpServer first");
    }

    logger_.log(LogLevel::kInfo, "Start executing TcpServer::start()");

    event_loop_->run();
}

void TcpServer::stop()
{
    logger_.log(LogLevel::kInfo, "Start executing TcpServer::stop()");

    available_ = false;

    clearConnections();

    event_loop_->shutdown();
}

void TcpServer::setReceiveCallback(TcpConnection::ReceiveCallback receive_callback)
{
    custom_receive_callback_ = std::move(receive_callback);
}

void TcpServer::connectCallback()
{
    sockaddr_in peer_address;
    int conn_fd = listen_socket_->accept(peer_address);
    if (conn_fd == -1) {
        logger_.log(LogLevel::kWarning, "The accept() call failed");
        return;
    }

    std::stringstream ss;
    ss << "Accept connection " << TcpConnection::addressToStr(peer_address) << " fd: " << conn_fd;
    logger_.log(LogLevel::kInfo, ss.str());

    addConnection(conn_fd, peer_address);
}

void TcpServer::handleMessage(TcpConnectionPtr connection)
{
    if (!connection) {
        return;
    }

    std::vector<char> data;
    uint32_t ret = connection->readFromBuffer(data, 100);
    std::string message(data.begin(), data.end());

    std::stringstream ss;
    ss << __FUNCTION__ << ": " << __LINE__ << " Handle message from fd "
       << connection->fd() << "\n"
       << "Receive message: " << message;
    logger_.log(LogLevel::kInfo, ss.str());

    // Echo
    connection->writeToBuffer(data, data.size());
    connection->sendMessage();
}

void TcpServer::addConnection(int conn_fd, const sockaddr_in &address)
{
    const std::string& peer_address = TcpConnection::addressToStr(address);
    auto it = tcp_connection_map_.find(peer_address);
    if (it != tcp_connection_map_.end()) {
        return;
    }

    auto close_callback = std::bind(&TcpServer::removeConnection, this, peer_address);
    auto new_connection = std::make_shared<TcpConnection>(event_loop_, conn_fd, address, close_callback);
    new_connection->setReceiveCallBack(std::bind(&TcpServer::handleMessage, this, new_connection));
    tcp_connection_map_.insert(std::make_pair(peer_address, new_connection));

    std::stringstream ss;
    ss << "Add connection " << peer_address;
    logger_.log(LogLevel::kInfo, ss.str());

    printConnections();
}

void TcpServer::removeConnection(const std::string &peer_address)
{
    auto it = tcp_connection_map_.find(peer_address);
    if (it == tcp_connection_map_.end()) {
        return;
    }

    tcp_connection_map_.erase(it);

    std::stringstream ss;
    ss << " Remove connection " << peer_address;
    logger_.log(LogLevel::kInfo, ss.str());
}

void TcpServer::clearConnections()
{
    for (auto& connection : tcp_connection_map_) {
        removeConnection(connection.first);
    }
}

void TcpServer::printConnections() const
{
    std::stringstream ss;
    ss << "Print all connections " << "\n";
    for (const auto& connection : tcp_connection_map_) {
        ss << connection.first << " " << "fd: " << connection.second->fd() << "\n";
    }
    logger_.log(LogLevel::kInfo, ss.str());
}




