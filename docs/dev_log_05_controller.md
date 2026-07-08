# Task 5: 控制器层（Controller）与路由注册

## 创建日期
2026-07-08

## 概述
完成了 TakeAwayPlatform 项目的 Controller 层开发，每个 Controller 负责解析 HTTP 请求参数、调用相应的 Service 层方法、并设置 JSON 格式的 HTTP 响应。同时重写了 `rest_server.cpp` 的 `setup_routes()` 方法，注册了完整的 RESTful API 路由。

## 创建的文件

### Controller 头文件 (src/controller/)
| 文件 | 描述 |
|------|------|
| `user_controller.h` | UserController 类声明：register、login、getUserInfo |
| `product_controller.h` | ProductController 类声明：getProductList、getMerchantList |
| `order_controller.h` | OrderController 类声明：createOrder、mockPay、getOrderList、getOrderDetail |
| `address_controller.h` | AddressController 类声明：getList、add、update、delete |
| `merchant_controller.h` | MerchantController 类声明：acceptOrder、rejectOrder、getOrderList、updateProduct、addProduct、getProductList |
| `admin_controller.h` | AdminController 类声明：商家管理、用户管理、订单管理、菜品管理、分类管理、系统配置、审计日志 |

### Controller 实现文件 (src/controller/)
| 文件 | 描述 |
|------|------|
| `user_controller.cpp` | 用户注册、登录、个人信息查询实现 |
| `product_controller.cpp` | 菜品列表、商家列表查询实现 |
| `order_controller.cpp` | 订单创建、模拟支付、订单列表、订单详情实现 |
| `address_controller.cpp` | 地址 CRUD 实现 |
| `merchant_controller.cpp` | 商家接单/拒单、菜品管理实现（含 getMerchantId 辅助方法） |
| `admin_controller.cpp` | 管理员全部管理功能实现（商家审核、用户冻结、订单强制取消、菜品下架、分类管理、系统配置、审计日志） |

## 修改的文件

### src/http/rest_server.cpp
- 添加了 6 个 Controller 头文件的 include
- 完整替换了 `setup_routes()` 方法，移除了旧的 `/menu` 和 `/order` 示例路由
- 注册了 **33 个 API 路由**，分为三个区域：
  - **用户端（公开/需登录）**：注册、登录、个人信息、菜品列表、商家列表、订单 CRUD、地址 CRUD
  - **商家端（需商家角色）**：接单、拒单、订单列表、菜品管理
  - **管理端（需管理员角色）**：商家审核、用户管理、订单管理、菜品下架、分类管理、系统配置、审计日志

## API 路由汇总

### 公开路由
| 方法 | 路径 | 说明 |
|------|------|------|
| POST | `/api/register` | 用户注册 |
| POST | `/api/login` | 用户登录 |

### 用户端（需登录）
| 方法 | 路径 | 说明 |
|------|------|------|
| GET | `/api/user/info` | 获取个人信息 |
| GET | `/api/product/list` | 获取菜品列表 |
| GET | `/api/merchant/list` | 获取商家列表 |
| POST | `/api/order/create` | 创建订单 |
| POST | `/api/pay/mock` | 模拟支付 |
| GET | `/api/order/list` | 获取订单列表 |
| GET | `/api/order/detail` | 获取订单详情 |
| GET | `/api/address/list` | 获取地址列表 |
| POST | `/api/address/add` | 新增地址 |
| PUT | `/api/address/update` | 更新地址 |
| DELETE | `/api/address/delete` | 删除地址 |

### 商家端（需商家角色）
| 方法 | 路径 | 说明 |
|------|------|------|
| POST | `/api/merchant/order/accept` | 商家接单 |
| POST | `/api/merchant/order/reject` | 商家拒单 |
| GET | `/api/merchant/order/list` | 商家订单列表 |
| PUT | `/api/merchant/product/update` | 商家修改菜品 |
| POST | `/api/merchant/product/add` | 商家新增菜品 |
| GET | `/api/merchant/product/list` | 商家菜品列表 |

### 管理端（需管理员角色）
| 方法 | 路径 | 说明 |
|------|------|------|
| POST | `/api/admin/merchant/approve` | 审核商家 |
| GET | `/api/admin/merchant/list` | 获取商家列表 |
| PUT | `/api/admin/merchant/close` | 强制下线商家 |
| GET | `/api/admin/user/list` | 获取用户列表 |
| PUT | `/api/admin/user/freeze` | 冻结/解冻用户 |
| GET | `/api/admin/order/list` | 获取订单列表 |
| POST | `/api/admin/order/forceCancel` | 强制取消订单 |
| PUT | `/api/admin/product/forceDown` | 强制下架菜品 |
| GET | `/api/admin/category/list` | 获取分类列表 |
| POST | `/api/admin/category/add` | 新增分类 |
| PUT | `/api/admin/category/update` | 更新分类 |
| DELETE | `/api/admin/category/delete` | 删除分类 |
| GET | `/api/admin/config/list` | 获取系统配置 |
| POST | `/api/admin/config/update` | 更新系统配置 |
| GET | `/api/admin/log/list` | 获取审计日志 |

### 系统路由
| 方法 | 路径 | 说明 |
|------|------|------|
| GET | `/` | 健康检查 |
| GET | `/health` | 健康检查（含服务状态） |

## 架构设计

### Controller 设计模式
- 每个 Controller 构造函数接收 `DatabaseHandler*` 指针
- 方法签名统一为 `void methodName(const httplib::Request& req, httplib::Response& res)`
- Controller 职责：解析请求参数 → 调用 Service → 设置 JSON 响应
- 鉴权通过 `AuthMiddleware` 完成，鉴权失败时 middlware 已设置 401/403 响应，Controller 直接 return
- 所有响应格式统一为 `application/json`

### 鉴权流程
- 公开接口（register/login）不需要鉴权
- 用户端接口使用 `AuthMiddleware::authenticate()`（验证 token，不限制角色）
- 商家端接口使用 `AuthMiddleware::requireMerchant()`（验证 token + 商家角色 role=1）
- 管理端接口使用 `AuthMiddleware::requireAdmin()`（验证 token + 管理员角色 role=2）

### 路由注册模式
- 使用 `[this, &req, &res]` lambda 捕获
- 通过 `threadPool.enqueue()` 异步处理请求
- 通过 `acquire_db_handler()` / `release_db_handler()` 管理数据库连接
- 外层 try-catch 捕获异常，返回 500 错误

## 依赖关系
```
Controller → Service → DAO → DatabaseHandler
Controller → AuthMiddleware → JwtUtils
```
