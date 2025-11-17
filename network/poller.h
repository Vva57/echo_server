#ifndef POLLER_H
#define POLLER_H

#include <vector>
#include <string>

inline constexpr uint32_t kMaxEpollEventsCount = 100;

class EventLoop;
class Channel;
class Logger;
struct epoll_event;
class Poller
{
public:
    explicit Poller(EventLoop* event_loop);
    virtual ~Poller() = default;

    virtual bool init() = 0;
    // 修改前：未传入引用导致段错误
    // Pass the channel vector by reference so implementations can fill
    // the caller's container with available channels.
    virtual int poll(int timeout, std::vector<Channel*>& channel_vec) = 0;
    virtual void updateChannel(Channel* channel) = 0;

// 允许子类访问logger_
protected:
    // 值类型：各Poller维护一份Logger副本，将导致不必要的拷贝及资源浪费。
    // 指针类型：适用于依赖注入，可延迟注入。生命周期由外部控制，需判空及避免双重释放。
    // 引用类型：同适用于依赖注入（“不拥有，仅使用”），相较于指针类型对象始终有效，
    // 可确保非空并避免拷贝。
    Logger& logger_;
    EventLoop* event_loop_;
};

// 管理epoll文件描述符，注册/修改/删除Channel，将就绪epoll_event转换为Channel*。
class EPoller : public Poller
{
public:
    explicit EPoller(EventLoop* event_loop);
    ~EPoller();

    bool init() override;

    int poll(int timeout, std::vector<Channel*>& channel_vec) override;

    void updateChannel(Channel* channel) override;

    static std::string operationToStr(int operation);

private:
    void appendAvailableChannels(int nfds, std::vector<Channel*>& channel_vec);

    bool update(Channel* channel, int operation);

private:
    int epoll_fd_;
    std::vector<epoll_event> event_vec_;
};

#endif // POLLER_H
