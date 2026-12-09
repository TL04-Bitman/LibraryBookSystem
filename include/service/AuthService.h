#pragma once

#include <string>

#include "db/DbConnection.h"

// 角色枚举
enum class Role { Admin, Reader, Guest };

// 登录认证服务 —— 接口设计
// 说明：
//   按需求"先只实现图书管理和借阅归还"，登录功能暂不实现，仅给出接口设计。
//   实现要点（后续可照此落地）：
//     1. 密码一律存 SHA-256 哈希，登录时对输入做同样哈希后比对，不存/不比对明文；
//     2. 用 PreparedStatement 参数化查询，防止 SQL 注入；
//     3. 分别查 admin / reader 两张表，命中哪张即对应哪种角色，
//        可区分"用户不存在"与"密码错误"，避免用户名枚举。
class AuthService {
public:
    explicit AuthService(DbConnection& conn) : conn_(conn) {}

    // 登录校验：成功返回对应角色，失败返回 Role::Guest
    Role login(const std::string& username, const std::string& password);

    // 注册读者（调用 ReaderDao::insert）
    bool registerReader(const std::string& username, const std::string& password,
                        const std::string& name);

private:
    DbConnection& conn_;
};
