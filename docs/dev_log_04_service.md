# Dev Log 04 - 业务服务层（Service）实现

## 创建日期
2026-07-08

## 概述
实现了 TakeAwayPlatform 项目的业务服务层（Service 层），共 6 个 Service 类，涵盖用户、产品、订单、地址、商家和管理员的所有核心业务逻辑。

## 架构设计

### Service 层设计原则
- 每个 Service 构造函数接收 `DatabaseHandler* db` 裸指针，不拥有数据库连接的所有权
- Service 方法中直接调用 `db->query(sql)` 和 `db->execute(sql)` 执行 SQL
- 每个 Service 方法独立处理请求，无共享状态
- 统一 JSON 响应格式：`{"code": 200/4xx/5xx, "data": ..., "msg": "..."}`
- 所有字符串输入通过 `escapeSql()` 方法进行 SQL 注入防护

### SQL 注入防护
每个 Service 私有方法 `escapeSql()` 对单引号、反斜杠、双引号进行转义处理。

## 文件清单

### 1. UserService (`src/service/user_service.h`, `src/service/user_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `registerUser` | 用户注册 | 检查用户名唯一性 → hashPassword → INSERT users |
| `login` | 用户登录 | 查询用户 → 验证状态（冻结返回403）→ 验证密码 → 生成 JWT Token |
| `getUserInfo` | 获取用户信息 | 查询用户 → maskPhone 手机号脱敏（中间4位替换为****） |
| `getAllUsers` | 用户列表（分页） | 支持 keyword 模糊搜索 username/phone |
| `freezeUser` | 冻结/解冻用户 | UPDATE users SET status |

### 2. ProductService (`src/service/product_service.h`, `src/service/product_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `getProductList` | 菜品列表（分页+筛选） | JOIN category + merchants，支持 merchantId/categoryId 筛选 |
| `getMerchantList` | 商家列表（分页） | 仅返回 status=1 的商家 |
| `getProductById` | 菜品详情 | JOIN category + merchants 获取完整信息 |

### 3. OrderService (`src/service/order_service.h`, `src/service/order_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `createOrder` | 创建订单 | 解析 items → 验证商品存在+状态+库存 → OrderUtils::generateOrderId → INSERT orders + order_item → UPDATE stock 扣减库存 |
| `mockPay` | 模拟支付 | 验证订单归属 → 验证 status==0（待支付）→ UPDATE status=1 |
| `getOrderList` | 订单列表（分页） | role==0 按 user_id，role==1 按 merchant_id，role==2 全部；支持 status 筛选 |
| `getOrderDetail` | 订单详情 | JOIN users + merchants 获取订单信息，子查询获取 order_item 列表 |

### 4. AddressService (`src/service/address_service.h`, `src/service/address_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `getAddressList` | 地址列表 | SELECT BY user_id，按 is_default DESC 排序 |
| `addAddress` | 添加地址 | isDefault==1 时先取消旧默认地址，再 INSERT |
| `updateAddress` | 更新地址 | 验证地址归属 userId，isDefault==1 时先取消旧默认 |
| `deleteAddress` | 删除地址 | 验证归属后 DELETE |

### 5. MerchantService (`src/service/merchant_service.h`, `src/service/merchant_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `acceptOrder` | 接单 | 验证 merchant_id 匹配 + status==1 → UPDATE status=2 |
| `rejectOrder` | 拒单 | 验证权限和状态 → 遍历 order_item 恢复库存 → UPDATE status=4 + cancel_reason |
| `getOrderList` | 商家订单列表 | 按 merchant_id 查询，支持 status 筛选 |
| `updateProduct` | 更新菜品 | 验证产品属于该商家 → 更新 price/stock/status |
| `addProduct` | 添加菜品 | 验证必填字段 → INSERT INTO products |
| `getProductList` | 商家菜品列表 | 按 merchant_id 查询，JOIN category 获取分类名 |

### 6. AdminService (`src/service/admin_service.h`, `src/service/admin_service.cpp`)
| 方法 | 功能 | 关键逻辑 |
|------|------|----------|
| `approveMerchant` | 审核商家 | UPDATE merchants SET status |
| `getMerchantList` | 商家列表 | JOIN users 获取用户名 |
| `closeMerchant` | 关闭商家 | UPDATE merchants status=2 + UPDATE products status=0 |
| `getUserList` | 用户列表 | 支持 keyword 搜索 |
| `freezeUser` | 冻结用户 | UPDATE users SET status |
| `getOrderList` | 全量订单列表 | 支持 status 筛选 |
| `forceCancelOrder` | 强制取消订单 | 验证状态（status!=3 可取消）→ 恢复库存 → 更新状态 → writeAuditLog |
| `forceDownProduct` | 强制下架菜品 | UPDATE products SET status=0 |
| `getCategoryList` | 分类列表 | ORDER BY sort_order |
| `addCategory` | 添加分类 | INSERT INTO category |
| `updateCategory` | 更新分类 | UPDATE category |
| `deleteCategory` | 删除分类 | 检查 category_id 关联的菜品数，>0 返回错误 |
| `getConfigList` | 系统配置列表 | SELECT FROM system_config |
| `updateConfig` | 更新系统配置 | UPSERT 逻辑（存在则 UPDATE，不存在则 INSERT） |
| `getLogList` | 审计日志列表 | SELECT FROM audit_log 分页 |

## 订单状态说明
| status | 含义 |
|--------|------|
| 0 | 待支付 |
| 1 | 已支付/待接单 |
| 2 | 已接单/配送中 |
| 3 | 已完成 |
| 4 | 已取消 |

## 关键实现要点
1. **库存扣减**：createOrder 中先创建订单，再依次扣减库存，通过 `WHERE stock >= quantity` 原子性保证
2. **库存恢复**：rejectOrder 和 forceCancelOrder 中遍历 order_item，逐一恢复 product.stock
3. **商家关闭级联**：closeMerchant 同时将商家所有产品下架
4. **分类删除保护**：deleteCategory 前检查关联菜品数，防止误删
5. **审计日志**：forceCancelOrder 操作写入 audit_log 表
6. **手机号脱敏**：getUserInfo 和 getAllUsers 返回前对 phone 做中间4位替换处理
