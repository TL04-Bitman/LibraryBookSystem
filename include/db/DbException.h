#pragma once

#include <exception>
#include <string>

// 数据库异常类型
// 设计说明：
//   * 统一用异常传递数据库错误，避免每个函数都返回错误码，让业务层代码更清晰；
//   * 额外保存错误码（MySQL errno），便于排障与日志记录。
class DbException : public std::exception {
public:
    explicit DbException(const std::string& message, int code = 0)
        : message_(message), code_(code) {}

    // 返回错误信息，供 catch (...) 后统一打印日志
    const char* what() const noexcept override { return message_.c_str(); }

    int code() const noexcept { return code_; }

private:
    std::string message_;
    int code_;
};
