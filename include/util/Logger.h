#pragma once

#include <string>

// 日志级别
enum class LogLevel { Debug, Info, Warn, Error };

// 简单日志工具
// 设计说明：
//   * 统一输出格式 "[时间] [级别] 内容"，便于排查问题；
//   * 业务层捕获异常后统一记录，避免错误信息散落各处、被静默吞掉。
class Logger {
public:
    static void log(LogLevel level, const std::string& message);
    static void info(const std::string& message);
    static void warn(const std::string& message);
    static void error(const std::string& message);

private:
    static const char* levelString(LogLevel level);
};
