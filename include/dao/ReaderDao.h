#pragma once

#include <string>
#include <vector>

#include "db/DbConnection.h"
#include "entity/Reader.h"

// 读者数据访问对象（DAO）—— 接口设计
// 说明：
//   按需求"先只实现图书管理和借阅归还"，读者管理暂不实现，仅给出接口设计。
//   实现方式与 BookDao 完全一致：PreparedStatement 参数化 SQL + ResultSet 映射实体。
class ReaderDao {
public:
    explicit ReaderDao(DbConnection& conn) : conn_(conn) {}

    // 注册读者（新增），返回自增 ID；用户名冲突时抛异常或返回 0
    unsigned long long insert(const Reader& reader);

    // 按用户名查询（登录用），查到返回 true
    bool findByUsername(const std::string& username, Reader& out);

    // 按主键查询
    bool findById(unsigned long long id, Reader& out);

    // 查询全部读者
    std::vector<Reader> findAll();

    // 删除读者（按 ID）；删除前需校验该读者无未归还借阅记录
    bool remove(unsigned long long id);

private:
    DbConnection& conn_;
};
