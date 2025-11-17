#include "eventloop.h"

#include <sstream>

#include "log/logger.h"
#include "channel.h"
#include "poller.h"

EventLoop::EventLoop()
    : logger_(Logger::getInstance()),
    available_channel_vec_(kMaxChannelsCount) 
{
}

EventLoop::~EventLoop()
{
    shutdown();
}

bool EventLoop::isLooping() const
{
    return is_looping_;
}

bool EventLoop::isAvailable() const
{
    return (is_available_ && !is_shutdown_);
}

void EventLoop::shutdown()
{
    is_shutdown_ = true;
}

bool EventLoop::init()
{
    poller_ = std::make_unique<EPoller>(this);
    if (!poller_->init()) {
        return false;
    }

    logger_.log(LogLevel::kInfo, "The Poller::init() call succeed");

    is_shutdown_ = false;
    is_available_ = true;

    return true;
}

void EventLoop::run()
{
    if (!isAvailable()) {
        return;
    }

    logger_.log(LogLevel::kInfo, "Event loop starts to run");

    is_looping_ = true;
    is_shutdown_ = false;

    int nfds = -1;
    while (!is_shutdown_) {
        available_channel_vec_.clear();

        nfds = poller_->poll(kDefaultTimeout, available_channel_vec_);

        if (nfds == -1) {
            if (errno == EINTR) {
                logger_.log(LogLevel::kWarning, "Poller::poll() was interrupted by system call");
            } else {
                logger_.log(LogLevel::kWarning, "The Poller::poll() call failed");
            }
        } else if (nfds == 0) {
            logger_.log(LogLevel::kInfo, "Poller::poll() timed out");
        } else {
            printAvailableChannelVec(nfds);
            dispatchEvents(nfds);
        }
    }

    logger_.log(LogLevel::kInfo, "Event loop starts to shutdown");
    is_looping_ = false;
}

void EventLoop::updateChannel(Channel *channel)
{
    if (!isAvailable()) {
        return;
    }

    poller_->updateChannel(channel);
}

void EventLoop::dispatchEvents(int n)
{
    for (int i = 0; i < n; ++i) {
        available_channel_vec_[i]->handleEvent();
    }
}

void EventLoop::printAvailableChannelVec(int n) const
{
    std::stringstream ss;
    ss << "There are " << n << " available events in total" << std::endl;
    for (int i = 0; i < n; ++i) {
        ss << "Channel: " << available_channel_vec_[i] << " "
            << "fd: " << available_channel_vec_[i]->fd() << " "
            << "events: " << Channel::eventsToStr(available_channel_vec_[i]->events()) << " "
            << "revents: " << Channel::eventsToStr(available_channel_vec_[i]->revents());
    }

    logger_.log(LogLevel::kInfo, ss.str());
}
