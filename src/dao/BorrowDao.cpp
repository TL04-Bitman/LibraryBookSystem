#include "dao/BorrowDao.h"

#include <memory>

#include "db/PreparedStatement.h"
#include "db/ResultSet.h"

namespace {

// 联表查询列：借阅记录 + 图书书名 + 读者姓名
const char* kBorrowColumns =
    "r.id, r.book_id, r.reader_id, r.borrow_time, r.due_time, r.return_time, "
    "r.status, b.title, rd.name";

BorrowRecord rowToRecord(ResultSet& rs) {
    BorrowRecord rec;
    rec.id = rs.getLongLong(0);
    rec.bookId = rs.getLongLong(1);
    rec.readerId = rs.getLongLong(2);
    rec.borrowTime = rs.getString(3);
    rec.dueTime = rs.getString(4);
    rec.returnTime = rs.isNull(5) ? "" : rs.getString(5);
    rec.status = rs.getInt(6);
    rec.bookTitle = rs.getString(7);
    rec.readerName = rs.getString(8);
    return rec;
}

}  // namespace

unsigned long long BorrowDao::insert(const BorrowRecord& record) {
    // 借出时间取数据库 NOW()，应还时间 = NOW() + 借阅天数
    PreparedStatement stmt(conn_,
        "INSERT INTO borrow_record (book_id, reader_id, borrow_time, due_time, status) "
        "VALUES (?, ?, NOW(), DATE_ADD(NOW(), INTERVAL ? DAY), 1)");
    stmt.setLongLong(0, record.bookId);
    stmt.setLongLong(1, record.readerId);
    stmt.setInt(2, record.borrowDays);
    stmt.executeUpdate();
    return conn_.lastInsertId();
}

bool BorrowDao::findById(unsigned long long id, BorrowRecord& out) {
    PreparedStatement stmt(conn_,
        "SELECT r.id, r.book_id, r.reader_id, r.borrow_time, r.due_time, "
        "r.return_time, r.status, b.title, rd.name "
        "FROM borrow_record r "
        "JOIN book b ON r.book_id = b.id "
        "JOIN reader rd ON r.reader_id = rd.id "
        "WHERE r.id = ?");
    stmt.setLongLong(0, id);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    if (!rs->next()) {
        return false;
    }
    out = rowToRecord(*rs);
    return true;
}

bool BorrowDao::markReturned(unsigned long long id) {
    PreparedStatement stmt(conn_,
        "UPDATE borrow_record SET return_time = NOW(), status = 2 WHERE id = ?");
    stmt.setLongLong(0, id);
    return stmt.executeUpdate() > 0;
}

std::vector<BorrowRecord> BorrowDao::findByReader(unsigned long long readerId) {
    std::vector<BorrowRecord> result;
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBorrowColumns +
        " FROM borrow_record r "
        "JOIN book b ON r.book_id = b.id "
        "JOIN reader rd ON r.reader_id = rd.id "
        "WHERE r.reader_id = ? ORDER BY r.id DESC");
    stmt.setLongLong(0, readerId);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    while (rs->next()) {
        result.push_back(rowToRecord(*rs));
    }
    return result;
}

std::vector<BorrowRecord> BorrowDao::findActiveByReader(unsigned long long readerId) {
    std::vector<BorrowRecord> result;
    PreparedStatement stmt(conn_,
        std::string("SELECT ") + kBorrowColumns +
        " FROM borrow_record r "
        "JOIN book b ON r.book_id = b.id "
        "JOIN reader rd ON r.reader_id = rd.id "
        "WHERE r.reader_id = ? AND r.status = 1 ORDER BY r.id DESC");
    stmt.setLongLong(0, readerId);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    while (rs->next()) {
        result.push_back(rowToRecord(*rs));
    }
    return result;
}

bool BorrowDao::isBookBorrowed(unsigned long long bookId) {
    PreparedStatement stmt(conn_,
        "SELECT id FROM borrow_record WHERE book_id = ? AND status = 1 LIMIT 1");
    stmt.setLongLong(0, bookId);
    std::unique_ptr<ResultSet> rs(stmt.executeQuery());
    return rs->next();
}
