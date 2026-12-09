#include "service/AuthService.h"

// 登录认证服务 —— 接口设计（暂未实现）
// 说明：
//   按需求"先只实现图书管理和借阅归还"，登录功能仅给出接口设计与实现要点。
//   实现要点：
//     1. 对输入密码做 SHA-256 哈希后与库中存储的哈希比对（不比对明文）；
//     2. 先查 admin 表、再查 reader 表，命中哪张即返回对应角色；
//     3. 区分"用户不存在 / 密码错误"，避免用户名枚举；
//     4. 全部使用 PreparedStatement 参数化查询，防止 SQL 注入。

Role AuthService::login(const std::string& username, const std::string& password) {
    (void)username;
    (void)password;
    return Role::Guest;  // TODO: 实现 admin / reader 两表凭证校验
}

bool AuthService::registerReader(const std::string& username, const std::string& password,
                                 const std::string& name) {
    (void)username;
    (void)password;
    (void)name;
    return false;  // TODO: 调用 ReaderDao::insert 完成注册
}
