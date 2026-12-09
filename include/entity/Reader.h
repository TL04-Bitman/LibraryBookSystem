#pragma once

#include <string>

// 读者实体：对应 reader 表的一行
struct Reader {
    unsigned long long id = 0;
    std::string username;
    std::string password;  // 存储 SHA-256 哈希值，不存明文
    std::string name;
    std::string phone;
    std::string email;
    int status = 1;        // 1正常 0禁用
    std::string createdAt;
};
