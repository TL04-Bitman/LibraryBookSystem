#include "db/ResultSet.h"

#include <cstdlib>
#include <cstring>

#include "db/DbException.h"

ResultSet::ResultSet(MYSQL_STMT* stmt, unsigned int columnCount)
    : stmt_(stmt), columnCount_(columnCount) {
    // 为每列分配稳定的缓冲区并构建结果绑定结构
    buffers_.resize(columnCount);
    bindings_.resize(columnCount);
    isNulls_.resize(columnCount);
    lengths_.resize(columnCount);

    std::memset(bindings_.data(), 0, sizeof(MYSQL_BIND) * columnCount);

    for (unsigned int i = 0; i < columnCount; ++i) {
        buffers_[i].resize(kBufferSize);
        bindings_[i].buffer_type = MYSQL_TYPE_STRING;
        bindings_[i].buffer = buffers_[i].data();
        bindings_[i].buffer_length = static_cast<unsigned long>(kBufferSize);
        bindings_[i].is_null = &isNulls_[i];
        bindings_[i].length = &lengths_[i];
    }

    if (mysql_stmt_bind_result(stmt_, bindings_.data()) != 0) {
        throw DbException(std::string("绑定结果列失败: ") + mysql_stmt_error(stmt_));
    }
}

ResultSet::~ResultSet() = default;

bool ResultSet::next() {
    // mysql_stmt_fetch 返回 0 表示成功取到一行，MYSQL_NO_DATA 表示已取完
    return mysql_stmt_fetch(stmt_) == 0;
}

std::string ResultSet::getString(int column) {
    if (isNull(column)) {
        return std::string();
    }
    return std::string(buffers_[column].data(), lengths_[column]);
}

int ResultSet::getInt(int column) {
    return std::atoi(getString(column).c_str());
}

long long ResultSet::getLongLong(int column) {
    return std::atoll(getString(column).c_str());
}

bool ResultSet::isNull(int column) {
    return isNulls_[column] != 0;
}
