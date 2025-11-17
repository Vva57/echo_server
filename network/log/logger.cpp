#include "logger.h"

#include <iomanip> // 用于格式化输入输出，std::put_time()
#include <iostream>

Logger& Logger::getInstance()
{
    static Logger instance;
    return instance;
}

Logger::~Logger()
{
    if (log_file_.is_open()) {
        log_file_.close();
    }
}

void Logger::setLogFile(const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (log_file_.is_open()) {
        log_file_.close();
    }

    log_file_.open(path, std::ios::out | std::ios::app); // 调用失败不主动抛出异常
    if (!log_file_.is_open()) {
        throw std::runtime_error("The open() of log_file_ failed: " + path);
    }
}

void Logger::log(const LogLevel level, const std::string &message)
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::string timestamp = getTimeStamp();
    std::string level_str = logLevelToStr(level);

    std::ostream& os = log_file_.is_open() ? log_file_ : std::cout;
    os << "[" << timestamp << "] [" << level_str << "] " << message << std::endl;
}

std::string Logger::getTimeStamp()
{
    using namespace std::chrono;
    auto now = system_clock::now();
    // 将time_point转为自1970-01-01秒数
    auto time = system_clock::to_time_t(now);

    std::tm tm;
#if defined(_MSC_VER) // MSVC编译器（默认处于Windows系统）
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Logger::logLevelToStr(const LogLevel level)
{
    switch (level) {
        case LogLevel::kInfo: {
            return "INFO";
        }
        case LogLevel::kWarning: {
            return "WARNING";
        }
        case LogLevel::kError: {
            return "ERROR";
        default: {
            return "UNKNOWN";
        }
    }
    }
}
