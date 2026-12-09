#pragma once

#include <string>
#include <vector>

#include "db/DbConnection.h"
#include "entity/Book.h"

// 图书数据访问对象（DAO）
// 设计说明（面试重点）：
//   * DAO 层只负责对 book 表的 SQL 操作，把"数据访问"与"业务逻辑"分离；
//   * 所有 SQL 均通过 PreparedStatement 参数化，防止 SQL 注入；
//   * 不持有连接所有权，仅引用外部传入的连接（由调用方统一管理生命周期）。
class BookDao {
public:
    explicit BookDao(DbConnection& conn) : conn_(conn) {}

    // 新增图书，返回新记录的自增 ID
    unsigned long long insert(const Book& book);

    // 按主键查询，查到返回 true 并填充 out
    bool findById(unsigned long long id, Book& out);

    // 按书名模糊查询
    std::vector<Book> findByTitle(const std::string& title);

    // 按作者模糊查询
    std::vector<Book> findByAuthor(const std::string& author);

    // 按 ISBN 精确查询（ISBN 唯一）
    bool findByIsbn(const std::string& isbn, Book& out);

    // 修改图书（按 ID），返回是否有记录被更新
    bool update(const Book& book);

    // 删除图书（按 ID），返回是否有记录被删除
    bool remove(unsigned long long id);

    // 查询全部图书
    std::vector<Book> findAll();

    // 借出时扣减可借数量（available_count > 0 才更新，防止超借）
    bool decreaseAvailable(unsigned long long id);

    // 归还时增加可借数量
    bool increaseAvailable(unsigned long long id);

private:
    DbConnection& conn_;
};
