#include "dao/BookDao.h"

#include <memory>

#include "db/PreparedStatement.h"
#include "db/ResultSet.h"

namespace {

// book 表查询列（保持各查询语句结果列顺序一致，供 rowToBook 使用）
const char* kBookColumns =
    "id, title, author, isbn, publisher, publish_year, category, "
    "total_count, available_count, created_at, updated_at";

// 将结果集当前行映射为 Book 实体
// 注意：列下标从 0 开始，顺序与 kBookColumns 严格对应
Book rowToBook(ResultSet& rs) {
    Book b;
    b.id = rs.getLongLong(0);
    b.title = rs.getString(1);
    b.author = rs.getString(2);
    b.isbn = rs.getString(3);
    b.publisher = rs.isNull(4) ? "" : rs.getString(4);
    b.publishYear = rs.isNull(5) ? 0 : rs.getInt(5);
    b.category = rs.isNull(6) ? "" : rs.getString(6);
    b.totalCount = rs.getInt(7);
    b.availableCount = rs.getInt(8);
    b.createdAt = rs.getString(9);
    b.updatedAt = rs.getString(10);
    return b;
}

}  // namespace

unsigned long long BookDao::insert(const Book& book) {
    PreparedStatement stmt(conn_,
        "INSERT INTO book (title, author, isbn, publisher, publish_year, category, "
        "total_count, available_count) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
    stmt.setString(0, book.title);
    stmt.setString(1, book.author);
    stmt.setString(2, book.isbn);
    stmt.setString(3, book.publisher);
    stmt.setInt(4, book.publishYear);
    stmt.setString(5, book.category);
    stmt.setInt(6, static_cast<int>(book.totalCount));
    stmt.setInt(7, static_cast<int>(book.availableCount));
    stmt.executeUpdate();
    return conn_.lastInsertId();
}

bool BookDao::findById(unsigned long long id, Book& out) {
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBookColumns + " FROM book WHERE id = ?");
    stmt.setLongLong(0, id);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    if (!rs->next()) {
        return false;
    }
    out = rowToBook(*rs);
    return true;
}

std::vector<Book> BookDao::findByTitle(const std::string& title) {
    std::vector<Book> result;
    // 模糊匹配：% 通配符拼在参数两端，而用户输入本身仍走参数绑定，无注入风险
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBookColumns + " FROM book WHERE title LIKE ?");
    stmt.setString(0, "%" + title + "%");
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    while (rs->next()) {
        result.push_back(rowToBook(*rs));
    }
    return result;
}

std::vector<Book> BookDao::findByAuthor(const std::string& author) {
    std::vector<Book> result;
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBookColumns + " FROM book WHERE author LIKE ?");
    stmt.setString(0, "%" + author + "%");
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    while (rs->next()) {
        result.push_back(rowToBook(*rs));
    }
    return result;
}

bool BookDao::findByIsbn(const std::string& isbn, Book& out) {
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBookColumns + " FROM book WHERE isbn = ?");
    stmt.setString(0, isbn);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    if (!rs->next()) {
        return false;
    }
    out = rowToBook(*rs);
    return true;
}

bool BookDao::update(const Book& book) {
    PreparedStatement stmt(conn_,
        "UPDATE book SET title = ?, author = ?, isbn = ?, publisher = ?, "
        "publish_year = ?, category = ?, total_count = ?, available_count = ? "
        "WHERE id = ?");
    stmt.setString(0, book.title);
    stmt.setString(1, book.author);
    stmt.setString(2, book.isbn);
    stmt.setString(3, book.publisher);
    stmt.setInt(4, book.publishYear);
    stmt.setString(5, book.category);
    stmt.setInt(6, static_cast<int>(book.totalCount));
    stmt.setInt(7, static_cast<int>(book.availableCount));
    stmt.setLongLong(8, book.id);
    return stmt.executeUpdate() > 0;
}

bool BookDao::remove(unsigned long long id) {
    PreparedStatement stmt(conn_, "DELETE FROM book WHERE id = ?");
    stmt.setLongLong(0, id);
    return stmt.executeUpdate() > 0;
}

std::vector<Book> BookDao::findAll() {
    std::vector<Book> result;
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBookColumns + " FROM book ORDER BY id");
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    while (rs->next()) {
        result.push_back(rowToBook(*rs));
    }
    return result;
}

bool BookDao::decreaseAvailable(unsigned long long id) {
    // 关键：WHERE available_count > 0 条件更新，即使并发借阅也不会把库存借成负数
    PreparedStatement stmt(conn_,
        "UPDATE book SET available_count = available_count - 1 "
        "WHERE id = ? AND available_count > 0");
    stmt.setLongLong(0, id);
    return stmt.executeUpdate() > 0;
}

bool BookDao::increaseAvailable(unsigned long long id) {
    PreparedStatement stmt(conn_,
        "UPDATE book SET available_count = available_count + 1 WHERE id = ?");
    stmt.setLongLong(0, id);
    return stmt.executeUpdate() > 0;
}
