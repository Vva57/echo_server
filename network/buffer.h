#ifndef BUFFER_H
#define BUFFER_H

#include <stdint.h>
#include <vector>

// inline变量允许多个翻译单元共享同一实体
inline constexpr unsigned int kDefaultBufSize = 512;

class Logger;
class Buffer
{
public:
    explicit Buffer();
    virtual ~Buffer() = default;

    uint32_t readableSize() const;

    /**
     * @brief clear 重置索引并清空缓冲区
     */
    void clear();

    /**
     * @brief reset 仅重置索引，不释放内存
     */
    void reset();

    /**
     * @brief readFromFd 从句柄读取数据至缓冲区
     * @return 实际读取字节数
     */
    virtual int readFromFd(int fd);

    /**
     * @brief readFromFd 由缓冲区写入数据至句柄
     * @return 实际写入字节数
     */
    virtual int writeToFd(int fd);

    /**
     * @brief readFromBuffer 从缓冲区读取数据至buf
     * @param buf 目标buf
     * @param bytes 预期读取字节数
     * @return 实际读取字节数
     */
    virtual uint32_t readFromBuffer(std::vector<char>& buf, uint32_t bytes);

    /**
     * @brief writeToBuffer 由buf写入数据至缓冲区
     * @param buf 目标buf
     * @param bytes 预期写入字节数
     * @return 实际写入字节数
     */
    virtual uint32_t writeToBuffer(const std::vector<char>& buf, uint32_t bytes);

public:
    // C++ 11支持类内初始化static constexpr成员
    static constexpr int kAgain { -1 };
    static constexpr int kError { -2 };

private:
    Logger& logger_;

    std::vector<char> buffer_;
    uint32_t read_index_ { 0 }; // 当前读取buf位置
    uint32_t write_index_ { 0 }; // 当前写入buf位置
};

#endif // BUFFER_H
