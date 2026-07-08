# 开发记录 01 - 数据库初始化

**时间**: 2026-07-08

## 变更摘要

### 1. 创建 sql/init.sql
- 创建数据库 `TakeAwayDatabase`，字符集 utf8mb4
- 包含 8 张业务表：`user`、`merchant`、`category`、`product`、`address`、`orders`、`order_item`、`system_config`
- 包含 1 张审计日志表：`audit_log`
- 所有表使用 InnoDB 引擎，utf8mb4 字符集

### 2. 创建 sql/seed.sql
- 插入 3 个测试用户（admin、merchant1、user1）
- 插入 1 个测试商家（美味餐厅）
- 插入 4 个测试分类（热销推荐、主食、饮品、小吃）
- 插入 5 个测试菜品（宫保鸡丁、鱼香肉丝、米饭、可乐、薯条）
- 插入 1 个测试地址

### 3. 修改 CMakeLists.txt
- `include_directories` 新增目录：`${SOURCE_DIR}/dao`、`${SOURCE_DIR}/service`、`${SOURCE_DIR}/controller`、`${SOURCE_DIR}/middleware`、`${SOURCE_DIR}/utils`
- `file(GLOB_RECURSE SOURCES)` 新增扫描：`${SOURCE_DIR}/dao/*.cpp`、`${SOURCE_DIR}/service/*.cpp`、`${SOURCE_DIR}/controller/*.cpp`、`${SOURCE_DIR}/middleware/*.cpp`
- ssl 和 crypto 链接库已存在，无需修改

### 4. 创建 docs/ 目录
- 项目文档目录，用于存放开发记录和相关文档
