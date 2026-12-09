#pragma once

#include <vector>

#include "db/DbConnection.h"
#include "entity/BorrowRecord.h"

// 借阅记录数据访问对象（DAO）
class BorrowDao {
public:
    explicit BorrowDao(DbConnection& conn) : conn_(conn) {}

    // 插入借阅记录（借出时间取 NOW()，应还时间 = NOW() + borrowDays 天），返回自增 ID
    unsigned long long insert(const BorrowRecord& record);

    // 按主键查询
    bool findById(unsigned long long id, BorrowRecord& out);

    // 标记某条记录为已归还（return_time = NOW(), status = 2）
    bool markReturned(unsigned long long id);

    // 查询某读者的全部借阅记录（联表带出书名、读者名）
    std::vector<BorrowRecord> findByReader(unsigned long long readerId);

    // 查询某读者当前未归还的借阅记录（status = 1）
    std::vector<BorrowRecord> findActiveByReader(unsigned long long readerId);

    // 判断某图书当前是否处于"借出未还"状态（用于删除图书前的校验）
    bool isBookBorrowed(unsigned long long bookId);

private:
    DbConnection& conn_;
};
