#include "dao/ReaderDao.h"

// 读者管理 DAO —— 接口设计（暂未实现）
// 说明：
//   按需求"先只实现图书管理和借阅归还"，读者管理仅给出接口设计与实现要点。
//   落地时直接复用 BookDao 的同一套模式：
//     1. PreparedStatement 参数化 SQL（防注入）；
//     2. ResultSet 逐行读取并映射为 Reader 实体；
//     3. 唯一约束冲突（用户名重复）通过捕获 DbException 判断错误码 1062 处理。

unsigned long long ReaderDao::insert(const Reader& reader) {
    (void)reader;
    return 0;  // TODO: INSERT INTO reader (...) VALUES (?, ?, ...)
}

bool ReaderDao::findByUsername(const std::string& username, Reader& out) {
    (void)username;
    (void)out;
    return false;  // TODO: SELECT * FROM reader WHERE username = ?
}

bool ReaderDao::findById(unsigned long long id, Reader& out) {
    (void)id;
    (void)out;
    return false;  // TODO: SELECT * FROM reader WHERE id = ?
}

std::vector<Reader> ReaderDao::findAll() {
    return {};  // TODO: SELECT * FROM reader ORDER BY id
}

bool ReaderDao::remove(unsigned long long id) {
    (void)id;
    return false;  // TODO: 删除前校验无未归还借阅记录，再 DELETE
}
