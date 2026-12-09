# 图书馆管理系统（C++ + MySQL）

## 技术栈

| 层面 | 选型 |
| ---- | ---- |
| 语言 | C++（C++11，未使用 C++20 高级特性） |
| 数据库 | MySQL 8.x |
| 数据库访问 | MySQL C API（`libmysqlclient`，`mysql_stmt_*` 预处理语句封装） |
| 构建 | CMake（跨平台） |
| 交互 | 命令行 CLI（无 GUI / Web） |

## 目录结构

```
Library/
├── CMakeLists.txt              # 构建脚本（自动查找 MySQL C API）
├── README.md                   # 本说明文档
├── sql/
│   └── schema.sql              # 建表脚本 + 测试数据
├── include/
│   ├── db/                     # 数据库封装层
│   │   ├── DbConfig.h          #   连接配置结构体
│   │   ├── DbException.h       #   数据库异常类型
│   │   ├── DbConnection.h      #   连接封装（RAII）
│   │   ├── PreparedStatement.h #   预处理语句封装（RAII，防注入）
│   │   └── ResultSet.h         #   结果集封装（RAII）
│   ├── entity/                 # 实体层（纯数据对象）
│   │   ├── Book.h
│   │   ├── Reader.h
│   │   └── BorrowRecord.h
│   ├── dao/                    # 数据访问层（DAO）
│   │   ├── BookDao.h           #   图书 CRUD（已实现）
│   │   ├── BorrowDao.h         #   借阅记录（已实现）
│   │   └── ReaderDao.h         #   读者管理（接口设计）
│   ├── service/                # 业务逻辑层
│   │   ├── BorrowService.h     #   借书/还书事务（已实现）
│   │   └── AuthService.h       #   登录认证（接口设计）
│   └── util/
│       └── Logger.h            # 日志工具
└── src/                        # 对应实现 + 主程序
    ├── db/                     #   DbConnection.cpp / PreparedStatement.cpp / ResultSet.cpp
    ├── dao/                    #   BookDao.cpp / BorrowDao.cpp / ReaderDao.cpp
    ├── service/                #   BorrowService.cpp / AuthService.cpp
    ├── util/                   #   Logger.cpp
    └── main.cpp                # CLI 菜单入口
```

分层职责：`main(交互) -> service(业务) -> dao(数据访问) -> db(连接封装)`，
`entity` 作为各层间传递的纯数据结构，保证**职责单一、依赖单向**。

## 快速开始

### 1. 初始化数据库

```bash
mysql -u root -p < sql/schema.sql
```

脚本会创建数据库 `library`、4 张表（`book` / `reader` / `borrow_record` / `admin`）
并写入少量测试数据。

### 2. 编译

Linux（需安装 `libmysqlclient-dev`）：

```bash
mkdir build && cd build
cmake ..
make
```

Windows（VS / MinGW，需先安装 MySQL C API，并指定头文件与库路径）：

```powershell
mkdir build; cd build
cmake .. -DMYSQL_INCLUDE_DIR="C:/mysql/include" -DMYSQL_LIBRARY="C:/mysql/lib/libmysql.lib"
cmake --build .
```

### 3. 运行

```bash
./library_management   # Windows: library_management.exe
```

> 连接账号/密码在 `src/main.cpp` 的 `main()` 中配置（默认 `root` / 空密码），按需修改。

## 功能说明

### 已实现

- **图书管理**：新增、按书名模糊查询、按作者模糊查询、按 ISBN 精确查询、修改、删除、列出全部。
- **借阅与归还**：借书（校验库存 + 扣库存，事务）、还书（更新状态 + 加库存，事务）、按读者查询借阅记录。

### 接口设计

- **读者管理**（`ReaderDao`）：注册、按用户名/ID 查询、列表、删除，接口已在头文件给出，实现要点见注释。
- **登录认证**（`AuthService`）：管理员/读者两种角色校验，接口与设计要点见 `AuthService.h`。


## 关键设计点

### 1. 为什么用 MySQL C API + 预处理语句，而不是拼接 SQL？

- 拼接 SQL（`"SELECT * FROM book WHERE title='" + input + "'"`）会把用户输入当作 SQL 解析，
  一旦输入 `' OR '1'='1` 即可绕过查询条件，形成 **SQL 注入**。
- 本项目用 `mysql_stmt_prepare` 先提交"带占位符 `?`"的 SQL，再通过 `mysql_stmt_bind_param`
  把参数**单独**传给服务端，参数与 SQL 分离，从根本上杜绝注入。
- 同时预编译可复用执行计划，多次执行同一条 SQL 更高效。

### 2. 为什么用 RAII 管理连接 / 语句句柄？

- `DbConnection`、`PreparedStatement`、`ResultSet` 均在构造时获取资源、析构时释放，
  即使中途抛异常也能保证 `mysql_close` / `mysql_stmt_close` 被调用，避免连接/句柄泄漏。
- 三者都 `delete` 了拷贝构造与赋值，禁止共享同一个底层 `MYSQL*` 句柄，防止双重释放或悬挂指针。

### 3. 借书/还书为什么必须用事务？

- 借书 = 「插入借阅记录」 + 「`available_count - 1`」两步；还书 = 「更新记录状态」 + 「`available_count + 1`」。
- 若不用事务，任一步失败都会造成数据不一致（例如记录已插入但库存未扣）。
- 实现上：`beginTransaction()` 后 `try`，任何异常 `rollback()` 再原样抛出；全部成功才 `commit()`。

### 4. 如何防止并发超借？

- 扣库存使用**条件更新**：`UPDATE book SET available_count = available_count - 1 WHERE id = ? AND available_count > 0`，
  通过受影响行数判断是否真的扣减成功；即使多个借书请求并发，也无法把库存扣成负数。
- 相比 `SELECT ... FOR UPDATE` 悲观锁，条件更新在单条 SQL 内完成"检查 + 更新"，实现更简洁。

### 5. 分层与职责单一

- `entity` 纯数据、`dao` 只管 SQL、`service` 管业务规则、`main` 管交互，依赖单向不越层，
  便于单元测试与后续替换（例如把 CLI 换成别的入口，业务层无需改动）。


## 可扩展方向

- 密码已用 `SHA2()` 存储哈希，登录时同样哈希后比对即可；
- 逾期状态可在查询时用 `due_time < NOW()` 动态判断，无需定时任务维护；
- 连接配置可改为从命令行 / 配置文件读取；
- 可补充单元测试（DAO 层用 `DbConnection` 注入模拟或独立测试库）。

## 注意事项

- 删除图书前会校验是否有未归还借阅记录；即使绕过校验，外键约束也会阻止删除被引用的图书。
- Windows 下源码以 UTF-8 保存（CMake 已加 `/utf-8`），运行前建议控制台切到 UTF-8 代码页
  （`chcp 65001`），程序已在 `main()` 中自动设置，避免中文乱码。
- `reader` / `admin` 表的 `password` 字段存的是 SHA-256 哈希（测试数据已用 `SHA2()` 生成）。
