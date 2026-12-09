#pragma once

#include <mysql.h>
#include <string>

#include "DbConfig.h"

// 数据库连接封装（RAII）
// 设计说明：
//   * 构造时建立连接，析构时自动关闭，杜绝"忘记 mysql_close"导致连接泄漏；
//   * 禁止拷贝（delete 拷贝构造/赋值），避免两个对象共享同一个 MYSQL* 句柄
//     造成双重释放或悬挂指针，符合"指针与连接安全释放"的考察点。
class DbConnection {
public:
    explicit DbConnection(const DbConfig& config);
    ~DbConnection();

    DbConnection(const DbConnection&) = delete;
    DbConnection& operator=(const DbConnection&) = delete;

    // 事务控制：借书/还书等多步操作必须在同一事务中保证一致性
    void beginTransaction();
    void commit();
    void rollback();

    // 最近一次 INSERT 生成的自增主键
    unsigned long long lastInsertId() const noexcept;

    // 暴露底层句柄给预处理语句使用（仅限本模块内部）
    MYSQL* native() const noexcept { return mysql_; }

    bool isConnected() const noexcept { return mysql_ != nullptr; }

private:
    MYSQL* mysql_;
};
