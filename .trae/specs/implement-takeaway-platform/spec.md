# 模拟外卖平台后端系统 Spec

## Why
基于需求说明书和设计说明书，构建一个完整的模拟外卖平台后端系统。系统需支持普通用户、商家、管理员三种角色的核心业务功能，采用 C++ + cpp-httplib + MySQL 技术栈，实现分层架构（Controller-Service-DAO）和高并发处理能力。

## What Changes
- 新增三层架构：Controller 层（路由处理）、Service 层（业务逻辑）、DAO 层（数据访问）
- 新增 JWT 鉴权中间件，支持用户/商家/管理员三种角色
- 新增 bcrypt 密码加密（可通过 OpenSSL 实现）
- **BREAKING**: 替换 `./src/http/rest_server.cpp` 中的示例路由（`/menu`, `/order`），改为完整业务路由
- 新增数据库初始化脚本（建表 SQL）
- 新增订单号生成（Snowflake 算法变体）
- 新增防超卖机制（悲观锁 `SELECT ... FOR UPDATE`）
- 新增日志审计异步写入
- 部署目录为 `/opt/TakeAwayPlatform/`
- 修改 `config.json` 适配部署路径
- 修改 `CMakeLists.txt` 补充新源文件路径和 OpenSSL 链接

## Impact
- Affected specs: 全部业务模块（用户认证、菜品浏览、购物车、订单、支付、地址管理、商家管理、管理员功能）
- Affected code: `src/` 下所有文件、`config/config.json`、`CMakeLists.txt`、新增 `sql/` 目录

---

## ADDED Requirements

### Requirement: 用户登录与注册
系统 SHALL 提供用户登录和注册接口，使用 bcrypt 加密密码，JWT 签发 Token。

#### Scenario: 用户注册成功
- **WHEN** 用户提交 `POST /api/register` 携带 `{username, password, phone}`
- **THEN** 系统校验用户名唯一性，对密码进行 bcrypt 哈希，写入 user 表，返回 `{code: 200, msg: "注册成功"}`

#### Scenario: 用户登录成功
- **WHEN** 用户提交 `POST /api/login` 携带 `{username, password}`
- **THEN** 系统验证密码哈希，生成 JWT Token（包含 userId, role, exp），返回 `{code: 200, token, userInfo}`

#### Scenario: 用户名重复注册
- **WHEN** 用户提交已存在的用户名
- **THEN** 返回 `{code: 400, msg: "用户名已存在"}`

---

### Requirement: 用户端点餐与订单
系统 SHALL 提供菜品浏览、加入购物车、创建订单、模拟支付功能。

#### Scenario: 获取菜品列表
- **WHEN** 用户请求 `GET /api/product/list?merchantId=X&categoryId=Y`
- **THEN** 返回该商家/分类下的在售菜品列表

#### Scenario: 创建订单
- **WHEN** 用户提交 `POST /api/order/create` 携带 `{addressId, items: [{productId, quantity}]}`
- **THEN** 系统开启事务，使用 `SELECT ... FOR UPDATE` 锁定库存，扣减库存，生成订单号（时间戳+随机数+用户ID后四位），写入 orders 和 order_item 表，提交事务

#### Scenario: 库存不足创建订单失败
- **WHEN** 某菜品库存不足
- **THEN** 事务回滚，返回 `{code: 400, msg: "商品 xxx 库存不足"}`

#### Scenario: 模拟支付
- **WHEN** 用户提交 `POST /api/pay/mock` 携带 `{orderId}`
- **THEN** 校验订单状态为"待支付(0)"，更新为"待接单(1)"，返回 `{code: 200, msg: "支付成功"}`

#### Scenario: 重复支付
- **WHEN** 订单状态不是"待支付(0)"
- **THEN** 返回 `{code: 400, msg: "订单状态异常"}`

---

### Requirement: 用户端个人中心
系统 SHALL 提供个人信息查看、地址管理功能。

#### Scenario: 获取地址列表
- **WHEN** 用户请求 `GET /api/address/list`
- **THEN** 根据 Token 中的 userId 查询该用户所有地址，返回列表

#### Scenario: 新增地址
- **WHEN** 用户提交 `POST /api/address/add` 携带 `{contact, phone, detail, isDefault}`
- **THEN** 写入 address 表，若设为默认则先将其他地址取消默认

#### Scenario: 获取个人信息
- **WHEN** 用户请求 `GET /api/user/info`
- **THEN** 返回当前用户的 username, phone, role，手机号中间位脱敏

---

### Requirement: 商家端管理
系统 SHALL 提供商家接单/拒单、菜品管理功能，并进行权限校验。

#### Scenario: 商家接单
- **WHEN** 商家提交 `POST /api/merchant/order/accept` 携带 `{orderId}`
- **THEN** 校验该订单属于当前商家，状态为"待接单(1)"，更新为"配送中(2)"

#### Scenario: 商家拒单
- **WHEN** 商家提交 `POST /api/merchant/order/reject` 携带 `{orderId, reason}`
- **THEN** 校验权限，更新订单状态为"已取消(4)"，恢复库存

#### Scenario: 越权操作拒绝
- **WHEN** 商家尝试操作不属于自己店铺的订单
- **THEN** 返回 `{code: 403, msg: "无权操作"}`

#### Scenario: 商家修改菜品
- **WHEN** 商家提交 `PUT /api/merchant/product/update` 携带 `{productId, price, stock, status}`
- **THEN** 校验菜品属于当前商家，执行更新

#### Scenario: 商家查看订单列表
- **WHEN** 商家请求 `GET /api/merchant/order/list`
- **THEN** 返回该商家所有订单，支持按状态筛选

---

### Requirement: 管理员全局管控
系统 SHALL 提供商家审核、用户管理、全局订单监控、分类管理、系统配置功能。

#### Scenario: 审核商家
- **WHEN** 管理员提交 `POST /api/admin/merchant/approve` 携带 `{merchantId, status, reason}`
- **THEN** 更新商家状态，若审核通过则开通商家账号

#### Scenario: 冻结用户
- **WHEN** 管理员提交 `PUT /api/admin/user/freeze` 携带 `{userId, status}`
- **THEN** 更新 user.status，被冻结用户无法登录

#### Scenario: 强制取消订单
- **WHEN** 管理员提交 `POST /api/admin/order/forceCancel` 携带 `{orderId, reason}`
- **THEN** 校验订单状态可取消（已完成状态不可取消），开启事务恢复库存、更新订单状态、记录操作日志

#### Scenario: 强制下架菜品
- **WHEN** 管理员提交 `PUT /api/admin/product/forceDown` 携带 `{productId, reason}`
- **THEN** 更新 product.status 为下架，记录违规日志

#### Scenario: 删除分类（有菜品的分类拒绝删除）
- **WHEN** 管理员提交 `DELETE /api/admin/category/{id}`
- **THEN** 校验该分类下是否有菜品，有则返回 `{code: 400, msg: "该分类下存在菜品，无法删除"}`

#### Scenario: 系统配置更新
- **WHEN** 管理员提交 `POST /api/admin/config/update` 携带全局参数
- **THEN** 更新内存缓存和数据库中的配置

---

### Requirement: JWT 鉴权中间件
系统 SHALL 对所有非公开接口进行 JWT Token 验证和角色权限控制。

#### Scenario: 无 Token 访问受保护接口
- **WHEN** 请求未携带 Authorization Header
- **THEN** 返回 `{code: 401, msg: "未登录"}`

#### Scenario: 普通用户访问管理员接口
- **WHEN** 普通用户 Token 访问 `/api/admin/*`
- **THEN** 返回 `{code: 403, msg: "无权访问"}`

#### Scenario: 被冻结用户登录
- **WHEN** 被冻结用户提交登录请求
- **THEN** 返回 `{code: 403, msg: "账号已被冻结"}`

---

### Requirement: 数据库表结构
系统 SHALL 根据数据字典创建以下数据库表：
- `user`：用户表（id, username, password_hash, phone, role, status, create_time）
- `merchant`：商家表（id, user_id, shop_name, status）
- `category`：菜品分类表（id, name, sort）
- `product`：菜品表（id, merchant_id, category_id, name, price, stock, status）
- `address`：收货地址表（id, user_id, contact, phone, detail, is_default）
- `orders`：订单主表（id, user_id, merchant_id, address_id, total_price, status, create_time）
- `order_item`：订单详情表（id, order_id, product_id, quantity, price）
- `system_config`：系统配置表（id, config_key, config_value）

---

### Requirement: 开发记录文档
系统 SHALL 在每次开发步骤完成后，在 `./docs/` 目录下生成开发记录的 Markdown 文档。

#### Scenario: 开发记录
- **WHEN** 每完成一个 Task
- **THEN** 在 `./docs/` 目录下生成带时间戳的 markdown 文件，记录该步骤的修改内容和关键决策

---

### Requirement: API 响应规范
所有接口 SHALL 遵循统一的 JSON 响应格式。

#### Scenario: 成功响应
- **WHEN** 接口处理成功
- **THEN** 返回 `{code: 200, data: ...}` 或 `{code: 200, msg: "..."}`

#### Scenario: 失败响应
- **WHEN** 接口处理失败
- **THEN** 返回 `{code: 4xx/5xx, msg: "错误描述"}`
