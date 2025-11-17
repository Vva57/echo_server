#pragma once

#include <fstream>
#include <mutex>

enum class LogLevel
{
    kInfo,
    kWarning,
    kError
};

class Logger
{
public:
    // 返回唯一实例指针或引用
    static Logger& getInstance();
    ~Logger();

    /**
     * @brief 设置日志文件输出位置
     * @param path 文件相对/绝对路径
     */
    void setLogFile(const std::string& path);

    void log(const LogLevel level, const std::string& message);

private:
    // 单例类需私有构造并禁止对象拷贝
    Logger() = default;

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::string getTimeStamp();
    std::string logLevelToStr(const LogLevel level);

private:
    std::ofstream log_file_;
    std::mutex mutex_;
};
