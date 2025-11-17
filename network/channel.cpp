#include "channel.h"

#include <fcntl.h>
#include "sys/epoll.h"

#include "eventloop.h"

/**
 * @brief setNonBlocking 置文件描述符为非阻塞
 */
static void setNonBlocking(int fd)
{
    int flag = fcntl(fd, F_GETFL, 0); // 获取文件描述符当前状态，fcntl即file control
    if (flag == -1) { // 获取失败，fd无效
        return;
    }
    fcntl(fd, F_SETFL, flag | O_NONBLOCK);
}

Channel::Channel(EventLoop *event_loop, int fd)
    : event_loop_(event_loop),
    fd_(fd)
{
    setNonBlocking(fd_);
}

Channel::~Channel()
{
    setState(State::kDeleted);
}

void Channel::handleEvent()
{
    switch(revents_) {
    case EPOLLIN: { // 可读事件
        // 仅状态为State::kAdded时可触发回调，防止误处理未注册或已删除fd
        if (read_cb_ && state_ == State::kAdded) {
            read_cb_();
        }
        break;
    }
    case EPOLLOUT: { // 可写事件
        if (write_cb_ && state_ == State::kAdded) {
            write_cb_();
        }
        break;
    }
    case EPOLLERR: { // 异常事件
        if (exception_cb_ && state_ == State::kAdded) {
            exception_cb_();
        }
        break;
    }
    default:
        break;
    }
}

void Channel::update()
{
    if (!events_) {
        return;
    }

    if (event_loop_) {
        event_loop_->updateChannel(this);
    }
}

Channel::State Channel::state() const
{
    return state_;
}

void Channel::setState(State state)
{
    if (state_ == state) {
        return;
    }

    state_ = state;

    if (state_ == State::kAdded || state_ == State::kDeleted) {
        update();
    }
}

int Channel::fd() const
{
    return fd_;
}

int Channel::events() const
{
    return events_;
}

void Channel::setEvents(int events)
{
    if (events_ == events) {
        return;
    }

    events_ = events;

    update();
}

int Channel::revents() const
{
    return revents_;
}

void Channel::setRevents(int revents)
{
    if (revents_ == revents) {
        return;
    }

    revents_ = revents;
}

void Channel::setReadCallback(Callback read_cb)
{
    read_cb_ = std::move(read_cb);
}

void Channel::setWriteCallback(Callback write_cb)
{
    write_cb_ = std::move(write_cb);
}

void Channel::setExceptionCallback(Callback exception_cb)
{
    exception_cb_ = std::move(exception_cb);
}

std::string Channel::eventsToStr(int events)
{
    switch(events) {
    case EPOLLIN: 
        return "EPOLLIN event";
    case EPOLLOUT:
        return "EPOLLOUT event";
    case EPOLLERR:
        return "EPOLLERR event";
    default:
        return "None event";
    }
}
