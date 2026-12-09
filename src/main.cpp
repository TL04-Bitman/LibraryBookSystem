#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "db/DbConfig.h"
#include "db/DbConnection.h"
#include "db/DbException.h"
#include "dao/BookDao.h"
#include "dao/BorrowDao.h"
#include "service/BorrowService.h"
#include "util/Logger.h"

namespace {

// 读一行输入
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::cout.flush();
    std::string line;
    std::getline(std::cin, line);
    return line;
}

// 读整数（输入非法时反复提示）
long long readLong(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        try {
            size_t pos = 0;
            long long value = std::stoll(line, &pos);
            if (pos == line.size()) {
                return value;
            }
        } catch (...) {
            // 转换失败，进入重试
        }
        std::cout << "输入无效，请输入整数。\n";
    }
}

// 读字符串：输入为空时保留原值（用于修改时"回车保持不变"）
std::string readOrKeep(const std::string& prompt, const std::string& keep) {
    std::cout << prompt << " [" << keep << "]: ";
    std::cout.flush();
    std::string line;
    std::getline(std::cin, line);
    return line.empty() ? keep : line;
}

void printBook(const Book& b) {
    std::cout << "ID=" << b.id
              << " | 书名=" << b.title
              << " | 作者=" << b.author
              << " | ISBN=" << b.isbn
              << " | 出版社=" << b.publisher
              << " | 年份=" << b.publishYear
              << " | 分类=" << b.category
              << " | 馆藏=" << b.totalCount
              << " | 可借=" << b.availableCount << "\n";
}

void printRecord(const BorrowRecord& r) {
    std::cout << "记录ID=" << r.id
              << " | 书名=" << r.bookTitle
              << " | 读者=" << r.readerName
              << " | 借出=" << r.borrowTime
              << " | 应还=" << r.dueTime
              << " | 归还=" << (r.returnTime.empty() ? "未还" : r.returnTime)
              << " | 状态=" << (r.status == 1 ? "借出未还" : "已还") << "\n";
}

// 图书管理菜单
void bookMenu(BookDao& bookDao, BorrowDao& borrowDao) {
    bool running = true;
    while (running) {
        std::cout << "\n----- 图书管理 -----\n"
                  << "1. 新增图书\n"
                  << "2. 按书名查询\n"
                  << "3. 按作者查询\n"
                  << "4. 按 ISBN 查询\n"
                  << "5. 修改图书\n"
                  << "6. 删除图书\n"
                  << "7. 列出全部图书\n"
                  << "0. 返回上级\n";
        std::string choice = readLine("请选择: ");

        try {
            if (choice == "1") {
                Book b;
                b.title = readLine("书名: ");
                b.author = readLine("作者: ");
                b.isbn = readLine("ISBN: ");
                b.publisher = readLine("出版社: ");
                b.publishYear = static_cast<int>(readLong("出版年份: "));
                b.category = readLine("分类: ");
                b.totalCount = static_cast<unsigned int>(readLong("馆藏数量: "));
                b.availableCount = b.totalCount;  // 新书可借数量 = 馆藏数量
                unsigned long long id = bookDao.insert(b);
                std::cout << "新增成功，图书 ID = " << id << "\n";
                Logger::info("新增图书: " + b.title);
            } else if (choice == "2") {
                std::string title = readLine("书名关键字: ");
                auto books = bookDao.findByTitle(title);
                std::cout << "共 " << books.size() << " 条结果：\n";
                for (const auto& b : books) printBook(b);
            } else if (choice == "3") {
                std::string author = readLine("作者关键字: ");
                auto books = bookDao.findByAuthor(author);
                std::cout << "共 " << books.size() << " 条结果：\n";
                for (const auto& b : books) printBook(b);
            } else if (choice == "4") {
                std::string isbn = readLine("ISBN: ");
                Book b;
                if (bookDao.findByIsbn(isbn, b)) {
                    printBook(b);
                } else {
                    std::cout << "未找到该 ISBN 对应的图书。\n";
                }
            } else if (choice == "5") {
                unsigned long long id =
                    static_cast<unsigned long long>(readLong("要修改的图书 ID: "));
                Book b;
                if (!bookDao.findById(id, b)) {
                    std::cout << "图书不存在。\n";
                } else {
                    // 直接回车则保留原值
                    b.title = readOrKeep("书名", b.title);
                    b.author = readOrKeep("作者", b.author);
                    b.isbn = readOrKeep("ISBN", b.isbn);
                    b.publisher = readOrKeep("出版社", b.publisher);
                    b.category = readOrKeep("分类", b.category);
                    b.publishYear = static_cast<int>(
                        readLong("出版年份 [" + std::to_string(b.publishYear) + "]: "));
                    b.totalCount = static_cast<unsigned int>(
                        readLong("馆藏数量 [" + std::to_string(b.totalCount) + "]: "));
                    b.availableCount = static_cast<unsigned int>(
                        readLong("可借数量 [" + std::to_string(b.availableCount) + "]: "));
                    std::cout << (bookDao.update(b) ? "修改成功。\n" : "修改失败。\n");
                }
            } else if (choice == "6") {
                unsigned long long id =
                    static_cast<unsigned long long>(readLong("要删除的图书 ID: "));
                // 删除前校验：有未归还借阅记录的图书不允许删除（外键约束也会兜底）
                if (borrowDao.isBookBorrowed(id)) {
                    std::cout << "该图书存在未归还借阅记录，不能删除。\n";
                } else {
                    std::cout << (bookDao.remove(id) ? "删除成功。\n" : "删除失败（图书不存在）。\n");
                }
            } else if (choice == "7") {
                auto books = bookDao.findAll();
                std::cout << "共 " << books.size() << " 本图书：\n";
                for (const auto& b : books) printBook(b);
            } else if (choice == "0") {
                running = false;
            } else {
                std::cout << "无效选项。\n";
            }
        } catch (const std::exception& e) {
            Logger::error(std::string("操作失败: ") + e.what());
        }
    }
}

// 借阅与归还菜单
void borrowMenu(BorrowService& service, BorrowDao& borrowDao) {
    bool running = true;
    while (running) {
        std::cout << "\n----- 借阅与归还 -----\n"
                  << "1. 借书\n"
                  << "2. 还书\n"
                  << "3. 查询借阅记录（按读者）\n"
                  << "0. 返回上级\n";
        std::string choice = readLine("请选择: ");

        try {
            if (choice == "1") {
                unsigned long long readerId =
                    static_cast<unsigned long long>(readLong("读者 ID: "));
                unsigned long long bookId =
                    static_cast<unsigned long long>(readLong("图书 ID: "));
                int days = static_cast<int>(readLong("借阅天数: "));
                service.borrowBook(readerId, bookId, days);
                std::cout << "借书成功。\n";
            } else if (choice == "2") {
                unsigned long long recordId =
                    static_cast<unsigned long long>(readLong("借阅记录 ID: "));
                service.returnBook(recordId);
                std::cout << "还书成功。\n";
            } else if (choice == "3") {
                unsigned long long readerId =
                    static_cast<unsigned long long>(readLong("读者 ID: "));
                auto records = borrowDao.findByReader(readerId);
                std::cout << "共 " << records.size() << " 条借阅记录：\n";
                for (const auto& r : records) printRecord(r);
            } else if (choice == "0") {
                running = false;
            } else {
                std::cout << "无效选项。\n";
            }
        } catch (const std::exception& e) {
            Logger::error(std::string("操作失败: ") + e.what());
        }
    }
}

}  // namespace

int main() {
#ifdef _WIN32
    // 控制台输入/输出使用 UTF-8 代码页，保证中文正确显示与录入
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // 连接配置：按实际环境修改用户名/密码
    DbConfig config;
    config.user = "root";
    config.password = "900530";
    config.database = "library";

    try {
        DbConnection conn(config);
        Logger::info("数据库连接成功");

        BookDao bookDao(conn);
        BorrowDao borrowDao(conn);
        BorrowService borrowService(conn, bookDao, borrowDao);

        bool running = true;
        while (running) {
            std::cout << "\n========== 图书馆管理系统 ==========\n"
                      << "1. 图书管理\n"
                      << "2. 借阅与归还\n"
                      << "0. 退出\n";
            std::string choice = readLine("请选择: ");
            if (choice == "1") {
                bookMenu(bookDao, borrowDao);
            } else if (choice == "2") {
                borrowMenu(borrowService, borrowDao);
            } else if (choice == "0") {
                running = false;
            } else {
                std::cout << "无效选项。\n";
            }
        }
    } catch (const DbException& e) {
        Logger::error(std::string("数据库异常: ") + e.what());
        return 1;
    } catch (const std::exception& e) {
        Logger::error(std::string("程序异常: ") + e.what());
        return 1;
    }
    return 0;
}
