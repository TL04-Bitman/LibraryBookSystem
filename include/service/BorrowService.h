#pragma once

#include <stdexcept>

#include "db/DbConnection.h"
#include "dao/BookDao.h"
#include "dao/BorrowDao.h"

// 借阅业务逻辑
// 设计说明（面试重点）：
//   * 借书 / 还书均涉及"借阅记录表 + 图书库存"两张表的改动，
//     必须放在同一个事务里，任一步失败都整体回滚，保证数据一致性；
//   * 使用条件更新 "available_count > 0" 防止并发超借（数据库层兜底）；
//   * 异常安全：beginTransaction 后 try/catch，任何异常都 rollback 再抛出。
class BorrowService {
public:
    BorrowService(DbConnection& conn, BookDao& bookDao, BorrowDao& borrowDao)
        : conn_(conn), bookDao_(bookDao), borrowDao_(borrowDao) {}

    // 借书
    //   readerId: 读者 ID
    //   bookId:   图书 ID
    //   days:     借阅天数
    void borrowBook(unsigned long long readerId, unsigned long long bookId, int days);

    // 还书
    //   borrowRecordId: 借阅记录 ID
    void returnBook(unsigned long long borrowRecordId);

private:
    DbConnection& conn_;
    BookDao& bookDao_;
    BorrowDao& borrowDao_;
};
