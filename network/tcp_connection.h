#pragma once

#include <functional>
#include <vector>
#include <memory>

#include <netinet/in.h>

// 各连接包括各自的socket、channel、输入/输出缓冲区，并置Channel的可读回调为TcpConnection::handleReadableEvent()。
struct sockaddr_in;
class EventLoop;
class Logger;
class Socket;
class Channel;
class Buffer;
class TcpConnection
{
public:
    using ReceiveCallback = std::function<void()>;
    using CloseCallback = std::function<void(std::string)>;

    TcpConnection(EventLoop* event_loop, int fd, 
        const sockaddr_in& address, 
        CloseCallback close_callback
        );
    ~TcpConnection();

    enum class State 
    {
        kEstablicked,
        kClose
    };

    State state() const;

    int fd() const;

    std::string peerAddressStr() const;

    const sockaddr_in& peerAddress() const;

    void setReceiveCallBack(ReceiveCallback receive_callback);

    int receiveMessage();

    int sendMessage();

    uint32_t readFromBuffer(std::vector<char>& buf, uint32_t bytes);

    uint32_t writeToBuffer(std::vector<char>& buf, uint32_t bytes);

    void disconnect();

    /**
     * @brief getIpFromAddress 将IPv4地址转为字符串
     */
    static std::string getIpFromAddress(const sockaddr_in& address);
    static uint16_t getPortFromAddress(const sockaddr_in& address);
    static std::string addressToStr(const std::string& ip, uint16_t port);
    static std::string addressToStr(const sockaddr_in& address);

private:
    void handleReadableEvent();

    void defaultReceiveCallback();
    
private:
    EventLoop* event_loop_;
    Logger& logger_;
    State state_ { State::kEstablicked } ;
    
    std::unique_ptr<Socket> socket_;
    std::unique_ptr<Channel> channel_;

    std::unique_ptr<Buffer> input_buf_; // 输入缓冲区
    std::unique_ptr<Buffer> output_buf_; // 输出缓冲区

    // 声明指针或引用仅需前向声明，定义对象本身需完整类型
    sockaddr_in peer_address_;

    ReceiveCallback receive_callback_;
    CloseCallback close_callback_;
};
