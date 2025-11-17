#include "buffer.h"

#include <unistd.h>
#include <sstream>

#include "log/logger.h"

Buffer::Buffer()
    : logger_(Logger::getInstance()),
    buffer_(kDefaultBufSize)
{}

uint32_t Buffer::readableSize() const
{
    if (write_index_ < read_index_) {
        return 0;
    }

    return (write_index_ - read_index_);
}

void Buffer::clear()
{
    read_index_ = 0;
    write_index_ = 0;
    buffer_.clear();
}

void Buffer::reset()
{
    read_index_ = 0;
    write_index_ = 0;
    buffer_.reserve(kDefaultBufSize);
}

int Buffer::readFromFd(int fd)
{
    int read_bytes = 0;

    while (true) {
        // buffer_.begin() + write_index_返回迭代器，解引用后取地址获取char*指针
        int ret = read(fd, &*(buffer_.begin() + write_index_), kDefaultBufSize);

        if (ret == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return kAgain;
            }
        } else if (ret == 0) { // End of file
            return 0;
        } else {
            write_index_ += ret;
            read_bytes += ret;
            // 若返回小于请求的字节数，即fd没有更多数据
            if (ret < kDefaultBufSize) {
                break;
            }
        }
    }

    std::stringstream ss;
    ss << "Read " << read_bytes << " bytes from fd " << fd;
    logger_.log(LogLevel::kInfo, ss.str());

    return read_bytes;
}

int Buffer::writeToFd(int fd)
{
    int ret = write(fd, &*(buffer_.begin() + read_index_), readableSize());
    reset(); // read_index_至write_index_的数据已全部发送，下次从头开始写入

    std::stringstream ss;
    ss << "Write " << ret << " bytes to fd " << fd;
    logger_.log(LogLevel::kInfo, ss.str());

    return ret;
}

uint32_t Buffer::readFromBuffer(std::vector<char> &buf, uint32_t bytes)
{
    if (!bytes) {
        return 0;
    }

    uint32_t read_bytes = 0;
    if (bytes > readableSize()) {
        read_bytes = readableSize();
    } else {
        read_bytes = bytes;
    }

    buf.resize(read_bytes);
    for (uint32_t i = 0; i < read_bytes; ++i) {
        buf[i] = buffer_[read_index_++];
    }

    std::stringstream ss;
    ss << "Read " << read_bytes << " bytes from buffer";
    logger_.log(LogLevel::kInfo, ss.str());

    if (!readableSize()) {
        reset();
    }

    return read_bytes;
}

uint32_t Buffer::writeToBuffer(const std::vector<char> &buf, uint32_t bytes)
{
    if (!bytes) {
        return 0;
    }

    buffer_.resize(buffer_.size() + bytes); // reserve()仅改变容量，访问将导致越界
    for (uint32_t i = 0; i < bytes; ++i) {
        buffer_[write_index_++] = buf[i];
    }

    std::stringstream ss;
    ss << "Write " << bytes << " bytes to buffer";
    logger_.log(LogLevel::kInfo, ss.str());

    return bytes;
}

