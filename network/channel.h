#ifndef CHANNEL_H
#define CHANNEL_H

#include <functional>

// 封装单个fd的关注事件及回调（可读/可写/异常），并在事件就绪时调用相应回调。
class EventLoop;
class Channel
{
public:
    using Callback = std::function<void()>;

    explicit Channel(EventLoop* event_loop, int fd);
    ~Channel();

    Channel(const Channel& other) = delete;
    Channel& operator=(const Channel& other) = delete;

    enum class State {
        kNew,
        kAdded,
        kDeleted
    };

    /**
     * @brief handleEvent 根据实际触发事件类型调用回调函数
     */
    void handleEvent();

    State state() const;
    /**
     * @brief setState 设置channel状态并令事件循环通知内核epoll对象更新fd状态
     * @param state
     */
    void setState(State state);

    int fd() const;

    int events() const;
    /**
     * @brief setEvents 设置感兴趣事件并令事件循环将其注册至内核epoll对象
     * @param events EPOLL_CTL_ADD、EPOLL_CTL_MOD、EPOLL_CTL_DEL
     */
    void setEvents(int events);

    int revents() const;
    void setRevents(int revents);

    void setReadCallback(Callback read_cb);
    void setWriteCallback(Callback write_cb);
    void setExceptionCallback(Callback exception_cb);

    static std::string eventsToStr(int events);

private:
    /**
     * @brief update 通知事件循环更新内核poller对象
     */
    void update();

private:
    EventLoop* event_loop_; // 所有者event_loop_
    State state_ { State::kNew }; // 标识Channel当前生命周期
    const int fd_; // I/O对象句柄（运行时确定且不可更改）
    int events_ { 0 }; // 感兴趣的事件类型
    int revents_ { 0 }; // 实际触发事件类型

    Callback read_cb_;
    Callback write_cb_;
    Callback exception_cb_;
};

#endif // CHANNEL_H
