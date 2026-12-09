#include "service/BorrowService.h"

#include <stdexcept>

#include "util/Logger.h"

void BorrowService::borrowBook(unsigned long long readerId, unsigned long long bookId,
                               int days) {
    if (days <= 0) {
        throw std::invalid_argument("借阅天数必须大于 0");
    }

    // 开启事务：借书涉及"插入借阅记录 + 扣减库存"两步，必须原子完成
    conn_.beginTransaction();
    try {
        // 1. 校验图书是否存在
        Book book;
        if (!bookDao_.findById(bookId, book)) {
            throw std::runtime_error("图书不存在");
        }

        // 2. 插入借阅记录
        BorrowRecord record;
        record.bookId = bookId;
        record.readerId = readerId;
        record.borrowDays = days;
        borrowDao_.insert(record);

        // 3. 扣减库存（条件更新：available_count > 0 才更新，防止并发超借）
        if (!bookDao_.decreaseAvailable(bookId)) {
            throw std::runtime_error("图书库存不足，无法借阅");
        }

        conn_.commit();
        Logger::info("借书成功: reader=" + std::to_string(readerId) +
                     ", book=" + std::to_string(bookId));
    } catch (...) {
        // 任一步失败都回滚，保证"记录已插入但库存未扣"这类不一致不会发生
        conn_.rollback();
        throw;  // 原样抛出，交给上层统一处理
    }
}

void BorrowService::returnBook(unsigned long long borrowRecordId) {
    conn_.beginTransaction();
    try {
        // 1. 校验借阅记录是否存在、是否已归还
        BorrowRecord record;
        if (!borrowDao_.findById(borrowRecordId, record)) {
            throw std::runtime_error("借阅记录不存在");
        }
        if (record.status != 1) {
            throw std::runtime_error("该记录已归还，无需重复操作");
        }

        // 2. 标记已归还
        borrowDao_.markReturned(borrowRecordId);

        // 3. 增加库存
        bookDao_.increaseAvailable(record.bookId);

        conn_.commit();
        Logger::info("还书成功: borrowRecord=" + std::to_string(borrowRecordId) +
                     ", book=" + std::to_string(record.bookId));
    } catch (...) {
        conn_.rollback();
        throw;
    }
}
