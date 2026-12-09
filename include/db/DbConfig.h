#pragma once

#include <string>

// 数据库连接配置
// 将连接参数集中到一个结构体，便于修改与复用；
// 后续可扩展为从配置文件 / 命令行读取，而无需改动连接类本身。
struct DbConfig {
    std::string host = "127.0.0.1";
    unsigned int port = 3306;
    std::string user = "root";
    std::string password = "";
    std::string database = "library";
    std::string charset = "utf8mb4";
};
