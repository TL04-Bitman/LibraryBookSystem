#pragma once

#include <string>

// 图书实体：对应 book 表的一行
// 纯数据对象（POJO），只承载字段，不包含业务逻辑，保证职责单一。
struct Book {
    unsigned long long id = 0;
    std::string title;
    std::string author;
    std::string isbn;
    std::string publisher;
    int publishYear = 0;
    std::string category;
    unsigned int totalCount = 0;
    unsigned int availableCount = 0;
    std::string createdAt;
    std::string updatedAt;
};
