#include "tcp_connection.h"

#include <sys/epoll.h>
#include <unistd.h>
#include <sstream>
#include <arpa/inet.h>

#include "log/logger.h"
#include "channel.h"
#include "buffer.h"
#include "socket.h"

TcpConnection::TcpConnection(EventLoop *event_loop, int fd, const sockaddr_in &address, CloseCallback close_callback)
    : event_loop_(event_loop),
    logger_(Logger::getInstance()),
    socket_(std::make_unique<Socket>(fd)),
    channel_(std::make_unique<Channel>(event_loop, fd)),
    input_buf_(std::make_unique<Buffer>()),
    output_buf_(std::make_unique<Buffer>()),
    peer_address_(address),
    close_callback_(std::move(close_callback))
{
    channel_->setEvents(EPOLLIN);
    // handleReadableEvent()隐含参数this指针
    channel_->setReadCallback(std::bind(&TcpConnection::handleReadableEvent, this));
}

TcpConnection::~TcpConnection()
{
    disconnect();
}

TcpConnection::State TcpConnection::state() const
{
    return state_;
}

int TcpConnection::fd() const
{
    return channel_->fd();
}

std::string TcpConnection::peerAddressStr() const
{
    return addressToStr(peer_address_);
}

void TcpConnection::setReceiveCallBack(ReceiveCallback receive_callback)
{
    receive_callback_ = std::move(receive_callback);
}

int TcpConnection::receiveMessage()
{
    if (state() == State::kClose) {
        return 0;
    }

    return input_buf_->readFromFd(channel_->fd());
}

int TcpConnection::sendMessage()
{
    if (state() == State::kClose) {
        return 0;
    }

    return output_buf_->writeToFd(channel_->fd());
}

uint32_t TcpConnection::readFromBuffer(std::vector<char> &buf, uint32_t bytes)
{
    if (state() == State::kClose) {
        return 0;
    }

    return input_buf_->readFromBuffer(buf, bytes);
}

uint32_t TcpConnection::writeToBuffer(std::vector<char> &buf, uint32_t bytes)
{
    if (state() == State::kClose) {
        return 0;
    }

    return output_buf_->writeToBuffer(buf, bytes);
}

void TcpConnection::disconnect()
{
    if (state() == State::kClose) {
        return;
    }

    channel_->setEvents(0);
    channel_->setState(Channel::State::kDeleted);
    ::close(channel_->fd());

    std::stringstream ss;
    ss << "Close connection " << peerAddressStr();
    logger_.log(LogLevel::kInfo, ss.str());
}

std::string TcpConnection::getIpFromAddress(const sockaddr_in& address)
{
    // INET_ADDRSTRLEN为IPv4地址最大长度常量
    char ip_str[INET_ADDRSTRLEN];
    // 将网络字节序转为点分十进制字符串，internet network to presentation
    // 参数分别为IPv4协议族（Address family internet）、IP地址字段（struct in_addr）、输出缓冲区及其大小
    std::string res = inet_ntop(AF_INET, &(address.sin_addr), ip_str, INET_ADDRSTRLEN);
    return res;
}

uint16_t TcpConnection::getPortFromAddress(const sockaddr_in &address)
{
    return ntohs(address.sin_port);
}

std::string TcpConnection::addressToStr(const std::string& ip, uint16_t port)
{
    std::string res;
    res += ip;
    res += ": ";
    res += std::to_string(port);
    return res;
}

std::string TcpConnection::addressToStr(const sockaddr_in& address)
{
    const std::string ip = TcpConnection::getIpFromAddress(address);
    uint16_t port = TcpConnection::getPortFromAddress(address);
    return TcpConnection::addressToStr(ip, port);
}

void TcpConnection::handleReadableEvent()
{
    if (state_ == TcpConnection::State::kClose) {
        return;
    }

    std::stringstream ss;

    const std::string& peer_address = this->peerAddressStr();
    int ret = receiveMessage();

    if (ret == Buffer::kAgain) {
        ss << __FUNCTION__ << ": " << __LINE__ << "No more data, read again";
        logger_.log(LogLevel::kInfo, ss.str());
    } else if (ret == Buffer::kError) {
        ss << __FUNCTION__ << ": " << __LINE__
           << "Read from " << peer_address
           << " failed. Close connection.";
        logger_.log(LogLevel::kWarning, ss.str());
        disconnect();
        close_callback_(peer_address);
    } else if (ret == 0) {
        ss << __FUNCTION__ << ": " << __LINE__ << " End of file. Close connection.";
        logger_.log(LogLevel::kWarning, ss.str());
        disconnect();
        close_callback_(peer_address);
    } else {
        if (receive_callback_) {
            receive_callback_();
        } else {
            defaultReceiveCallback();
        }
    }
}

void TcpConnection::defaultReceiveCallback()
{
    if (state_ == TcpConnection::State::kClose) {
        return;
    }

    logger_.log(LogLevel::kInfo, "Start executing defaultReceiveCallback()");

    std::stringstream ss;
    ss << __FUNCTION__ << ": " << __LINE__;
    std::vector<char> data;
    uint32_t ret = readFromBuffer(data, 100);
    std::string message(data.begin(), data.end());
    ss << " receive message: " << message;
    logger_.log(LogLevel::kInfo, ss.str());
}
