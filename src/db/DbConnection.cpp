#include "db/DbConnection.h"

#include "db/DbException.h"

DbConnection::DbConnection(const DbConfig& config) : mysql_(nullptr) {
    // 初始化连接句柄
    mysql_ = mysql_init(nullptr);
    if (mysql_ == nullptr) {
        throw DbException("mysql_init 失败：无法分配连接句柄");
    }

    // 设置字符集（在连接建立前生效，保证中文正确读写）
    mysql_options(mysql_, MYSQL_SET_CHARSET_NAME, config.charset.c_str());

    // 建立连接；失败时需先释放句柄再抛异常，避免泄漏
    if (mysql_real_connect(mysql_, config.host.c_str(), config.user.c_str(),
                           config.password.c_str(), config.database.c_str(),
                           config.port, nullptr, 0) == nullptr) {
        std::string msg = mysql_error(mysql_);
        mysql_close(mysql_);
        mysql_ = nullptr;
        throw DbException("连接数据库失败: " + msg);
    }
}

DbConnection::~DbConnection() {
    // RAII：析构时确保连接被关闭
    if (mysql_ != nullptr) {
        mysql_close(mysql_);
        mysql_ = nullptr;
    }
}

void DbConnection::beginTransaction() {
    // 事务控制语句无参数、无用户输入，直接使用 mysql_query 即可，无需预处理
    if (mysql_query(mysql_, "START TRANSACTION") != 0) {
        throw DbException(std::string("开启事务失败: ") + mysql_error(mysql_));
    }
}

void DbConnection::commit() {
    if (mysql_query(mysql_, "COMMIT") != 0) {
        throw DbException(std::string("提交事务失败: ") + mysql_error(mysql_));
    }
}

void DbConnection::rollback() {
    if (mysql_query(mysql_, "ROLLBACK") != 0) {
        throw DbException(std::string("回滚事务失败: ") + mysql_error(mysql_));
    }
}

unsigned long long DbConnection::lastInsertId() const noexcept {
    return mysql_insert_id(mysql_);
}
