#include "poller.h"

#include <sys/epoll.h>
#include <sstream>
#include <unistd.h> // close()
#include <string.h>

#include "log/logger.h"
#include "channel.h"

Poller::Poller(EventLoop *event_loop)
    : logger_(Logger::getInstance()),
    event_loop_(event_loop)
{}

EPoller::EPoller(EventLoop *event_loop)
    : Poller(event_loop),
    epoll_fd_(-1),
    event_vec_(kMaxEpollEventsCount)
{}

EPoller::~EPoller()
{
    if (epoll_fd_ != -1) {
        close(epoll_fd_); // 关闭文件描述符
    }
}

bool EPoller::init()
{
    // 令内核分配一个epoll对象，初始化红黑树及就绪队列，分别用于维护正在监听的fd列表及已触发事件的fd列表
    // 参数为max_size，Linux 2.6.8后该参数被忽略
    epoll_fd_ = epoll_create(10);

    if (epoll_fd_ < 0) {
        logger_.log(LogLevel::kError, "The epoll_create() call failed");
        return false;
    }

    std::stringstream ss;
    ss << "Create epoll fd " << epoll_fd_;
    logger_.log(LogLevel::kInfo, ss.str());

    return true;
}

int EPoller::poll(int timeout, std::vector<Channel *> &channel_vec)
{
    // 令内核查看就绪队列，并将触发事件复制至用户所传入的event_vec_数组
    // 返回就绪事件数量，移除本次返回事件或清空就绪队列（取决于LT或ET模式）
    // 就绪队列为空则阻塞等待
    int nfds = epoll_wait(epoll_fd_,
                          &*event_vec_.begin(), // 即数组首地址，等价于event_vec_.data()
                          static_cast<int>(event_vec_.size()),
                          timeout); // 指定超时时间（ms），-1即无限等待

    if (nfds == -1) {
        logger_.log(LogLevel::kWarning, "The epoll_wait() call failed");
    } else if (nfds == 0) {
        logger_.log(LogLevel::kInfo, "epoll_wait() timed out");
    } else { 
        std::stringstream ss; // 可将其视为std::ostringstream + std::istringstream
        ss << "epoll_wait() returned " << std::to_string(nfds) << " available events";
        logger_.log(LogLevel::kInfo, ss.str());

        appendAvailableChannels(nfds, channel_vec);
    }

    return nfds;
}

void EPoller::updateChannel(Channel *channel)
{
    if (!channel) {
        return;
    }

    if (channel->state() == Channel::State::kNew) {
        // 注册fd及其关注事件至内核监视列表（由epoll对象维护），即往红黑树插入一个节点
        if (update(channel, EPOLL_CTL_ADD)) {
            channel->setState(Channel::State::kAdded);
        }
    } else if (channel->state() == Channel::State::kAdded) {
        // 修改已有fd关注事件
        update(channel, EPOLL_CTL_MOD);
    } else if (channel->state() == Channel::State::kDeleted) {
        // 注销fd
        update(channel, EPOLL_CTL_DEL);
    }
}

std::string EPoller::operationToStr(int operation)
{
    switch (operation) {
    case EPOLL_CTL_ADD:
        return "EPOLL_CTL_ADD";
    case EPOLL_CTL_MOD:
        return "EPOLL_CTL_MOD";
    case EPOLL_CTL_DEL:
        return "EPOLL_CTL_DEL";
    default:
        return "None";
    }
}

void EPoller::appendAvailableChannels(int nfds, std::vector<Channel *> &channel_vec)
{
    if (nfds <= 0) {
        return;
    }

    for (int i = 0; i < nfds; ++i) {
        // 获取调用epoll_ctl()时存入指针
        Channel* channel = static_cast<Channel*>(event_vec_[i].data.ptr);
        channel->setRevents(event_vec_[i].events);
        channel_vec.push_back(channel);
    }
}

bool EPoller::update(Channel *channel, int operation)
{
    if (!channel) {
        return true;
    }

    std::stringstream ss;
    ss << __FUNCTION__ << ": " << __LINE__
        << " epoll fd: " << epoll_fd_ 
        << " operation: " << operation
        << " fd: " << channel->fd();
    logger_.log(LogLevel::kInfo, ss.str());

    epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = channel->events(); // 监听事件类型

    // 该变量用于保存用户自定义数据指针，用于事件就绪时获取存入指针
    // 此处指向Channel对象，以便事件回调时获取
    event.data.ptr = channel;
    if (epoll_ctl(epoll_fd_, operation, channel->fd(), &event) == -1) {
        logger_.log(LogLevel::kWarning, "The epoll_ctl() call failed");
        return false;
    }

    return true;
}
