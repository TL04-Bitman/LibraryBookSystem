#include "util/Logger.h"

#include <cstdio>
#include <ctime>

namespace {

// 获取当前时间字符串，格式：2026-12-07 10:30:00
std::string now() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32] = {0};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

}  // namespace

const char* Logger::levelString(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}

void Logger::log(LogLevel level, const std::string& message) {
    // 输出到标准输出；如需落盘可在此扩展为写文件
    std::printf("[%s] [%s] %s\n", now().c_str(), levelString(level), message.c_str());
}

void Logger::info(const std::string& message)  { log(LogLevel::Info, message); }
void Logger::warn(const std::string& message)  { log(LogLevel::Warn, message); }
void Logger::error(const std::string& message) { log(LogLevel::Error, message); }
