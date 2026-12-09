#pragma once

#include <string>

// 借阅记录实体：对应 borrow_record 表的一行
struct BorrowRecord {
    unsigned long long id = 0;
    unsigned long long bookId = 0;
    unsigned long long readerId = 0;
    std::string borrowTime;
    std::string dueTime;
    std::string returnTime;
    int status = 0;      // 1借出未还 2已还
    int borrowDays = 30; // 借阅天数（插入时用于计算应还时间 due_time）

    // 联表查询时填充的关联信息，便于直接展示
    std::string bookTitle;
    std::string readerName;
};
