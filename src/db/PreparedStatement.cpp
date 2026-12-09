#include "db/PreparedStatement.h"

#include <cstring>

#include "db/DbException.h"
#include "db/ResultSet.h"

PreparedStatement::PreparedStatement(DbConnection& conn, const std::string& sql)
    : conn_(conn), stmt_(nullptr) {
    stmt_ = mysql_stmt_init(conn.native());
    if (stmt_ == nullptr) {
        throw DbException("mysql_stmt_init 失败：无法分配语句句柄");
    }

    // 预编译 SQL（服务端解析并生成执行计划），后续只需传参数即可重复执行
    if (mysql_stmt_prepare(stmt_, sql.c_str(), sql.length()) != 0) {
        std::string msg = mysql_stmt_error(stmt_);
        mysql_stmt_close(stmt_);
        stmt_ = nullptr;
        throw DbException("预处理 SQL 失败: " + msg);
    }

    // 根据 SQL 中的占位符数量初始化参数存储
    unsigned long paramCount = mysql_stmt_param_count(stmt_);
    values_.resize(paramCount);
}

PreparedStatement::~PreparedStatement() {
    if (stmt_ != nullptr) {
        mysql_stmt_close(stmt_);
        stmt_ = nullptr;
    }
}

void PreparedStatement::checkIndex(int index) const {
    if (index < 0 || static_cast<size_t>(index) >= values_.size()) {
        throw DbException("参数下标越界：SQL 占位符数量为 " +
                          std::to_string(values_.size()));
    }
}

void PreparedStatement::setInt(int index, int value) {
    checkIndex(index);
    values_[index].type = BindValue::INT;
    values_[index].intValue = value;
}

void PreparedStatement::setLongLong(int index, long long value) {
    checkIndex(index);
    values_[index].type = BindValue::LONGLONG;
    values_[index].longValue = value;
}

void PreparedStatement::setString(int index, const std::string& value) {
    checkIndex(index);
    values_[index].type = BindValue::STRING;
    values_[index].strValue = value;  // 复制一份，保证 buffer 地址稳定
}

void PreparedStatement::bindParams() {
    // 无占位符的语句（如 SELECT ... ORDER BY id）无需绑定
    if (values_.empty()) {
        return;
    }

    binds_.resize(values_.size());
    std::memset(binds_.data(), 0, sizeof(MYSQL_BIND) * binds_.size());

    for (size_t i = 0; i < values_.size(); ++i) {
        const BindValue& v = values_[i];
        switch (v.type) {
            case BindValue::INT:
                binds_[i].buffer_type = MYSQL_TYPE_LONG;
                binds_[i].buffer = const_cast<char*>(
                    reinterpret_cast<const char*>(&values_[i].intValue));
                binds_[i].is_unsigned = 0;
                break;
            case BindValue::LONGLONG:
                binds_[i].buffer_type = MYSQL_TYPE_LONGLONG;
                binds_[i].buffer = const_cast<char*>(
                    reinterpret_cast<const char*>(&values_[i].longValue));
                binds_[i].is_unsigned = 0;
                break;
            case BindValue::STRING:
                binds_[i].buffer_type = MYSQL_TYPE_STRING;
                binds_[i].buffer = const_cast<char*>(values_[i].strValue.c_str());
                binds_[i].buffer_length =
                    static_cast<unsigned long>(values_[i].strValue.length());
                break;
        }
    }

    if (mysql_stmt_bind_param(stmt_, binds_.data()) != 0) {
        throw DbException(std::string("绑定参数失败: ") + mysql_stmt_error(stmt_));
    }
}

int PreparedStatement::executeUpdate() {
    bindParams();
    if (mysql_stmt_execute(stmt_) != 0) {
        throw DbException(std::string("执行 SQL 失败: ") + mysql_stmt_error(stmt_));
    }
    return static_cast<int>(mysql_stmt_affected_rows(stmt_));
}

ResultSet* PreparedStatement::executeQuery() {
    bindParams();
    if (mysql_stmt_execute(stmt_) != 0) {
        throw DbException(std::string("执行 SQL 失败: ") + mysql_stmt_error(stmt_));
    }
    // 把全部结果缓冲到客户端，便于逐行读取；配合 RAII 在结果集析构时释放
    if (mysql_stmt_store_result(stmt_) != 0) {
        throw DbException(std::string("缓冲结果集失败: ") + mysql_stmt_error(stmt_));
    }
    unsigned int columnCount = mysql_stmt_field_count(stmt_);
    return new ResultSet(stmt_, columnCount);
}
