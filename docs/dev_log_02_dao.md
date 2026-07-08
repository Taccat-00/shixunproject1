# DAO 数据访问层实现日志

## 概述
完成 TakeAwayPlatform 项目数据访问层（DAO）全部 6 个模块的实现，共 12 个源文件（6 个 .h + 6 个 .cpp），存放于 `src/dao/` 目录。

所有 DAO 类通过 `DatabaseHandler` 操作 MySQL 数据库，使用 `std::stringstream` 构建 SQL 语句，通过 `db->query()` 返回 `Json::Value`（数组格式）查询结果，通过 `db->execute()` 执行 INSERT/UPDATE/DELETE 操作。

## 文件清单

### 1. UserDAO（用户数据访问）
- **文件**: `src/dao/user_dao.h`, `src/dao/user_dao.cpp`
- **方法**:
  - `findByUsername(username)` — 按用户名查询用户
  - `findById(userId)` — 按 ID 查询用户
  - `insert(username, passwordHash, phone, role)` — 插入新用户
  - `updateStatus(userId, status)` — 更新用户状态
  - `findAll(page, pageSize, keyword)` — 分页查询用户列表（支持关键词模糊搜索）

### 2. MerchantDAO（商家数据访问）
- **文件**: `src/dao/merchant_dao.h`, `src/dao/merchant_dao.cpp`
- **方法**:
  - `findById(merchantId)` — 按 ID 查询商家
  - `findByUserId(userId)` — 按关联用户 ID 查询商家
  - `insert(userId, shopName)` — 插入新商家（默认状态 0）
  - `updateStatus(merchantId, status)` — 更新商家状态
  - `findAll(page, pageSize)` — 分页查询商家列表（JOIN user 获取用户名）

### 3. ProductDAO（商品数据访问）
- **文件**: `src/dao/product_dao.h`, `src/dao/product_dao.cpp`
- **方法**:
  - `findById(productId)` — 按 ID 查询商品（JOIN category 和 merchant）
  - `findByMerchant(merchantId, categoryId, page, pageSize)` — 按商家查询商品（支持分类过滤）
  - `findByCategory(categoryId)` — 按分类查询商品（仅状态=1）
  - `insert(merchantId, categoryId, name, price, stock)` — 插入新商品（默认状态 1）
  - `update(productId, price, stock, status)` — 更新商品信息
  - `updateStatus(productId, status)` — 更新商品状态
  - `findAll(page, pageSize)` — 分页查询所有商品
  - `countByCategory(categoryId)` — 统计分类下商品数量

### 4. OrderDAO（订单数据访问）
- **文件**: `src/dao/order_dao.h`, `src/dao/order_dao.cpp`
- **方法**:
  - `findById(orderId)` — 按 ID 查询订单（JOIN user 和 merchant）
  - `create(orderId, userId, merchantId, addressId, totalPrice, items)` — 创建订单（插入 orders + order_item + 扣减库存，事务由 Service 层管理）
  - `updateStatus(orderId, status, reason)` — 更新订单状态（可选追加备注）
  - `findByUser(userId, status, page, pageSize)` — 按用户查询订单
  - `findByMerchant(merchantId, status, page, pageSize)` — 按商家查询订单
  - `findAll(status, page, pageSize)` — 分页查询所有订单
  - `lockProductStock(productId)` — 锁定商品库存（SELECT FOR UPDATE，事务中使用）
  - `updateProductStock(productId, quantity)` — 扣减库存
  - `insertOrderItem(orderId, productId, quantity, price)` — 插入订单明细

### 5. AddressDAO（地址数据访问）
- **文件**: `src/dao/address_dao.h`, `src/dao/address_dao.cpp`
- **方法**:
  - `findByUser(userId)` — 查询用户所有地址（默认地址排前）
  - `insert(...)` — 插入新地址
  - `update(...)` — 更新地址信息
  - `deleteById(addressId)` — 删除地址
  - `setDefault(userId, addressId)` — 设置默认地址（先取消该用户所有默认，再设置指定地址）

### 6. CategoryDAO（分类数据访问）
- **文件**: `src/dao/category_dao.h`, `src/dao/category_dao.cpp`
- **方法**:
  - `findAll()` — 查询所有分类（按 sort_order 排序）
  - `insert(name, sortOrder)` — 插入新分类
  - `update(categoryId, name, sortOrder)` — 更新分类
  - `deleteById(categoryId)` — 删除分类
  - `countProductByCategory(categoryId)` — 统计分类下商品数量

## 设计要点
- 所有 DAO 通过构造函数注入 `std::unique_ptr<DatabaseHandler>` 实现数据源依赖注入
- SQL 使用 `std::stringstream` 拼接构建
- 金额单位为"分"（INT 类型）
- 订单 ID 由 Service 层生成后传入（BIGINT）
- 订单创建不在此层管理事务（由 Service 层协调）
- 分页查询统一使用 `LIMIT offset, pageSize` 模式
