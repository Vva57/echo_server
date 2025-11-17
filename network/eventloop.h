#ifndef EVENTLOOP_H
#define EVENTLOOP_H

#include <vector>
#include <memory>

constexpr int kDefaultTimeout = 100000;
constexpr uint32_t kMaxChannelsCount = 100;

// 事件循环，封装EPoller，轮询就绪事件并派发给Channel
class Logger;
class Poller;
class Channel;
class EventLoop
{
public:
    EventLoop();
    ~EventLoop();

    bool isLooping() const;

    bool isAvailable() const;

    void shutdown();

    /**
     * @brief init 创建Poller对象
     */
    bool init();

    void run();

    void updateChannel(Channel* channel);
private:
    void dispatchEvents(int n);

    void printAvailableChannelVec(int n) const;

private:
    Logger& logger_;

    std::unique_ptr<Poller> poller_;

    bool is_looping_ { false };
    bool is_shutdown_ { false };
    bool is_available_ { false };
 
    // 修改前：std::vector<Channel*> available_channel_vec_(kMaxChannelsCount);
    // Type name(args)在类内会被视为函数声明
    std::vector<Channel*> available_channel_vec_;
};

#endif // EVENTLOOP_H
