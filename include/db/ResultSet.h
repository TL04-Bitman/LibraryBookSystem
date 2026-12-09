#pragma once

#include <mysql.h>
#include <string>
#include <vector>

// 结果集封装（RAII）
// 设计说明：
//   * 由 PreparedStatement::executeQuery 创建，持有底层语句句柄的引用（借用，非拥有）；
//   * 统一以字符串方式读取各列，再按需用 getInt / getLongLong 转换，
//     简化了结果集的类型处理，NULL 值通过 isNull 显式判断。
class ResultSet {
public:
    ~ResultSet();

    // 移动到下一行，成功返回 true，无更多数据返回 false
    bool next();

    // 按列下标（从 0 开始）取值
    int getInt(int column);
    long long getLongLong(int column);
    std::string getString(int column);

    // 判断指定列是否为 NULL
    bool isNull(int column);

    unsigned int columnCount() const noexcept { return columnCount_; }

private:
    friend class PreparedStatement;

    // 仅由 PreparedStatement::executeQuery 创建
    ResultSet(MYSQL_STMT* stmt, unsigned int columnCount);

    MYSQL_STMT* stmt_;           // 借用 PreparedStatement 的语句句柄
    unsigned int columnCount_;

    static const size_t kBufferSize = 1024;  // 文本列缓冲区大小

    std::vector<std::vector<char>> buffers_;  // 每列的数据缓冲区（稳定内存）
    std::vector<MYSQL_BIND> bindings_;        // 结果绑定结构
    std::vector<my_bool> isNulls_;            // 每列是否为 NULL 的标志
    std::vector<unsigned long> lengths_;      // 每列实际字节长度
};
