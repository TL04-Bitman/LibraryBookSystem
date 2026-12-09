-- =============================================================
-- 图书馆管理系统 数据库建表脚本
-- 数据库：MySQL 8.x
-- 字符集：utf8mb4（支持中文与 emoji）
-- 存储引擎：InnoDB（支持事务、行锁、外键）
-- =============================================================

CREATE DATABASE IF NOT EXISTS library
    DEFAULT CHARACTER SET utf8mb4
    DEFAULT COLLATE utf8mb4_unicode_ci;

USE library;

-- -------------------------------------------------------------
-- 1. 图书表 book
-- 设计说明：
--   * total_count(馆藏总量) 与 available_count(可借数量) 分离，
--     借书扣 available_count、还书加 available_count，total 保持馆藏总数不变，
--     便于统计与防超借。
--   * isbn 建唯一索引，title/author 建普通索引，覆盖按书名/作者/ISBN 查询。
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS book (
    id              BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键，自增',
    title           VARCHAR(128)    NOT NULL                COMMENT '书名',
    author          VARCHAR(64)     NOT NULL                COMMENT '作者',
    isbn            VARCHAR(32)     NOT NULL                COMMENT 'ISBN，唯一',
    publisher       VARCHAR(64)     DEFAULT NULL            COMMENT '出版社',
    publish_year    SMALLINT        DEFAULT NULL            COMMENT '出版年份',
    category        VARCHAR(32)     DEFAULT NULL            COMMENT '分类',
    total_count     INT UNSIGNED    NOT NULL DEFAULT 0      COMMENT '馆藏总量',
    available_count INT UNSIGNED    NOT NULL DEFAULT 0      COMMENT '可借数量',
    created_at      DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at      DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    PRIMARY KEY (id),
    UNIQUE KEY uk_book_isbn (isbn),
    KEY idx_book_title (title),
    KEY idx_book_author (author)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='图书表';

-- -------------------------------------------------------------
-- 2. 读者表 reader
-- 设计说明：
--   * password 存储 SHA-256 哈希（而非明文），避免密码泄露风险。
--   * username 唯一索引，登录按用户名查询。
--   * status 用于禁用/启用账号（1正常 0禁用）。
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS reader (
    id         BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键，自增',
    username   VARCHAR(32)     NOT NULL                COMMENT '登录名，唯一',
    password   VARCHAR(64)     NOT NULL                COMMENT '密码（存 SHA-256 哈希）',
    name       VARCHAR(32)     NOT NULL                COMMENT '真实姓名',
    phone      VARCHAR(20)     DEFAULT NULL            COMMENT '联系电话',
    email      VARCHAR(64)     DEFAULT NULL            COMMENT '邮箱',
    status     TINYINT         NOT NULL DEFAULT 1      COMMENT '状态：1正常 0禁用',
    created_at DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '注册时间',
    PRIMARY KEY (id),
    UNIQUE KEY uk_reader_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='读者表';

-- -------------------------------------------------------------
-- 3. 借阅记录表 borrow_record
-- 设计说明：
--   * status 仅存 1(借出未还)/2(已还)，逾期状态在查询时动态计算
--     （due_time < NOW() 且 status=1 即为逾期），避免引入定时任务维护状态。
--   * book_id/reader_id 建立外键，保证引用完整性；建索引加速按读者/图书查询。
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS borrow_record (
    id          BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键，自增',
    book_id     BIGINT UNSIGNED NOT NULL                COMMENT '图书ID',
    reader_id   BIGINT UNSIGNED NOT NULL                COMMENT '读者ID',
    borrow_time DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '借出时间',
    due_time    DATETIME        NOT NULL                COMMENT '应还时间',
    return_time DATETIME        DEFAULT NULL            COMMENT '实际归还时间',
    status      TINYINT         NOT NULL DEFAULT 1      COMMENT '状态：1借出未还 2已还',
    PRIMARY KEY (id),
    KEY idx_borrow_reader (reader_id),
    KEY idx_borrow_book (book_id),
    KEY idx_borrow_status (status),
    CONSTRAINT fk_borrow_book   FOREIGN KEY (book_id)   REFERENCES book(id),
    CONSTRAINT fk_borrow_reader FOREIGN KEY (reader_id) REFERENCES reader(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='借阅记录表';

-- -------------------------------------------------------------
-- 4. 管理员表 admin（可选，用于管理员登录）
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS admin (
    id         BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键，自增',
    username   VARCHAR(32)     NOT NULL                COMMENT '登录名，唯一',
    password   VARCHAR(64)     NOT NULL                COMMENT '密码（存 SHA-256 哈希）',
    name       VARCHAR(32)     NOT NULL                COMMENT '姓名',
    created_at DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    PRIMARY KEY (id),
    UNIQUE KEY uk_admin_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='管理员表';

-- =============================================================
-- 测试数据
-- =============================================================
INSERT INTO book (title, author, isbn, publisher, publish_year, category, total_count, available_count) VALUES
('C++ Primer',       'Stanley B. Lippman', '9787111551333', '电子工业出版社', 2013, '计算机', 5, 5),
('Effective C++',    'Scott Meyers',       '9787115334671', '人民邮电出版社', 2011, '计算机', 3, 3),
('MySQL必知必会',    'Ben Forta',          '9787115191120', '人民邮电出版社', 2009, '数据库', 4, 4),
('深入理解计算机系统', 'Randal E. Bryant', '9787111544937', '机械工业出版社', 2016, '计算机', 2, 2);

INSERT INTO reader (username, password, name, phone, email) VALUES
('reader1', SHA2('123456', 256), '张三', '13800000001', 'zhangsan@example.com'),
('reader2', SHA2('123456', 256), '李四', '13800000002', 'lisi@example.com');

INSERT INTO admin (username, password, name) VALUES
('admin', SHA2('admin123', 256), '管理员');
