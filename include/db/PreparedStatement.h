#pragma once

#include <mysql.h>
#include <string>
#include <vector>

#include "DbConnection.h"

class ResultSet;

// 预处理语句封装（RAII）
// 设计说明（面试重点）：
//   * 使用 MySQL C API 的预处理语句（mysql_stmt_prepare / mysql_stmt_execute），
//     SQL 与参数分离传输，从根本上防止 SQL 注入（用户输入不会被当作 SQL 解析）；
//   * 参数占位符 ? 从 0 开始编号，类型通过 setInt / setLongLong / setString 明确指定；
//   * 析构时 mysql_stmt_close 释放语句句柄，与连接句柄一样遵循 RAII。
class PreparedStatement {
public:
    PreparedStatement(DbConnection& conn, const std::string& sql);
    ~PreparedStatement();

    PreparedStatement(const PreparedStatement&) = delete;
    PreparedStatement& operator=(const PreparedStatement&) = delete;

    // 参数绑定（在 execute 前需对所有占位符完成绑定）
    void setInt(int index, int value);
    void setLongLong(int index, long long value);
    void setString(int index, const std::string& value);

    // 执行 INSERT / UPDATE / DELETE，返回受影响行数
    int executeUpdate();

    // 执行 SELECT，返回结果集（调用者负责释放，返回值为空指针时表示无结果）
    ResultSet* executeQuery();

private:
    void checkIndex(int index) const;
    void bindParams();  // 执行前根据已设置参数统一构建 MYSQL_BIND

    // 参数值存储：
    // MYSQL_BIND.buffer 必须指向稳定内存（直到 execute 完成），
    // 因此把参数值复制保存在本对象内，而不是直接指向调用者的临时变量。
    // int 与 long long 分开存储，保证与 MYSQL_TYPE_LONG / MYSQL_TYPE_LONGLONG 的字节宽度一致。
    struct BindValue {
        enum Type { INT, LONGLONG, STRING } type;
        int intValue;
        long long longValue;
        std::string strValue;
    };

    DbConnection& conn_;
    MYSQL_STMT* stmt_;
    std::vector<BindValue> values_;   // 参数值（下标对应占位符序号）
    std::vector<MYSQL_BIND> binds_;   // 执行前构建的绑定结构
};
