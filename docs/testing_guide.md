# TakeAwayPlatform Postman 测试方案

## 1. 环境准备

### 1.1 服务启动

```bash
# 编译项目
cd /home/vboxuser/TakeAwayPlatform
cd build && cmake .. && make

# 启动服务（默认端口 9090）
cd build
./TakeAwayPlatform ../config/config.json
```

服务启动后，监听地址为 `http://0.0.0.0:9090`。

### 1.2 数据库初始化

```bash
# 登录 MySQL
mysql -u root -p

# 执行初始化脚本
source /home/vboxuser/TakeAwayPlatform/sql/init.sql

# 插入测试种子数据
source /home/vboxuser/TakeAwayPlatform/sql/seed.sql
```

种子数据脚本会创建以下预设用户（密码统一为 `123456`）：
- admin（管理员，role=2）
- merchant1（商家，role=1，对应 merchantId=1）
- user1（普通用户，role=0）

### 1.3 Postman 环境变量设置

在 Postman 中创建环境 `TakeAwayPlatform-Local`，配置以下变量：

| 变量名 | 初始值 | 说明 |
|--------|--------|------|
| `baseUrl` | `http://localhost:9090` | 服务地址 |
| `token` | （登录后自动设置） | JWT Token |

**自动设置 Token 的方法**：在登录接口的 Tests 脚本中添加：

```javascript
const res = pm.response.json();
if (res.code === 200 && res.data && res.data.token) {
    pm.environment.set("token", res.data.token);
}
```

---

## 2. 测试账号

| 角色 | 用户名 | 密码 | 说明 |
|------|--------|------|------|
| 管理员 | admin | 123456 | role=2，可访问所有管理端接口 |
| 商家 | merchant1 | 123456 | role=1，merchantId=1，店铺"美味餐厅" |
| 用户 | user1 | 123456 | role=0，有预设地址 |
| 用户 | buyer1 | 123456 | role=0，需注册后手动添加地址 |

> 注意：buyer1 不在种子数据中，需通过注册接口创建。

---

## 3. 接口测试清单

### 3.1 公开接口

---

#### 3.1.1 POST /api/register - 用户注册

**请求头**：无特殊要求

**请求体**：
```json
{
    "username": "buyer1",
    "password": "123456",
    "phone": "13800000003"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "注册成功"
}
```

**预期失败响应 - 重复注册**（400）：
```json
{
    "code": 400,
    "msg": "用户名已存在"
}
```

---

#### 3.1.2 POST /api/login - 用户登录

**请求头**：无特殊要求

**请求体**：
```json
{
    "username": "admin",
    "password": "123456"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "token": "eyJhbGciOiJIUzI1NiIs...",
        "userId": 1,
        "username": "admin",
        "role": 2
    },
    "msg": "登录成功"
}
```

**预期失败响应 - 密码错误**（400）：
```json
{
    "code": 400,
    "msg": "用户名或密码错误"
}
```

**预期失败响应 - 账号被冻结**（403）：
```json
{
    "code": 403,
    "msg": "账号已被冻结或未激活"
}
```

---

### 3.2 用户端接口

> 以下接口均需在请求头中携带 `Authorization: Bearer {{token}}`

---

#### 3.2.1 GET /api/user/info - 获取个人信息

**请求头**：
```
Authorization: Bearer {{token}}
```

**请求体**：无

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "id": 3,
        "username": "user1",
        "phone": "138****0002",
        "role": 0,
        "status": 1,
        "create_time": "2026-07-08 10:00:00"
    }
}
```

---

#### 3.2.2 GET /api/product/list - 获取菜品列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| merchantId | int | 按商家筛选 |
| categoryId | int | 按分类筛选 |
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/product/list?merchantId=1&categoryId=1&page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 1,
                "merchant_id": 1,
                "merchant_name": "美味餐厅",
                "category_id": 1,
                "category_name": "热销推荐",
                "name": "宫保鸡丁",
                "price": 2500,
                "stock": 100,
                "status": 1,
                "create_time": "2026-07-08 10:00:00"
            }
        ],
        "total": 5,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.2.3 GET /api/merchant/list - 获取商家列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/merchant/list?page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 1,
                "user_id": 2,
                "shop_name": "美味餐厅",
                "status": 1,
                "create_time": "2026-07-08 10:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.2.4 POST /api/order/create - 创建订单

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "merchantId": 1,
    "addressId": 1,
    "items": [
        {
            "productId": 1,
            "quantity": 2
        },
        {
            "productId": 3,
            "quantity": 1
        }
    ]
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "orderId": 30001,
        "totalPrice": 5200
    },
    "msg": "下单成功"
}
```

**预期失败响应 - 库存不足**（400）：
```json
{
    "code": 400,
    "msg": "库存不足: 需要 999, 当前库存 100"
}
```

**预期失败响应 - 产品已下架**（400）：
```json
{
    "code": 400,
    "msg": "产品已下架: 5"
}
```

**预期失败响应 - 数据不完整**（400）：
```json
{
    "code": 400,
    "msg": "订单数据不完整"
}
```

---

#### 3.2.5 POST /api/pay/mock - 模拟支付

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "orderId": 30001
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "支付成功"
}
```

**预期失败响应 - 订单状态不允许支付**（400）：
```json
{
    "code": 400,
    "msg": "订单状态不允许支付"
}
```

**预期失败响应 - 无权操作**（403）：
```json
{
    "code": 403,
    "msg": "无权操作该订单"
}
```

**预期失败响应 - 订单不存在**（404）：
```json
{
    "code": 404,
    "msg": "订单不存在"
}
```

---

#### 3.2.6 GET /api/order/list - 获取订单列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| status | int | 订单状态筛选：0待支付, 1待接单, 2配送中, 3已完成, 4已取消 |
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/order/list?status=0&page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 30001,
                "user_id": 3,
                "username": "user1",
                "merchant_id": 1,
                "merchant_name": "美味餐厅",
                "address_id": 1,
                "total_price": 5200,
                "status": 0,
                "cancel_reason": null,
                "create_time": "2026-07-08 12:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.2.7 GET /api/order/detail - 获取订单详情

**请求头**：无（公开接口，但实际建议携带 token）

**查询参数**：

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| orderId | int | 是 | 订单ID |

**请求示例**：`GET {{baseUrl}}/api/order/detail?orderId=30001`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "id": 30001,
        "user_id": 3,
        "username": "user1",
        "merchant_id": 1,
        "merchant_name": "美味餐厅",
        "address_id": 1,
        "total_price": 5200,
        "status": 0,
        "cancel_reason": null,
        "create_time": "2026-07-08 12:00:00",
        "items": [
            {
                "id": 1,
                "product_id": 1,
                "product_name": "宫保鸡丁",
                "quantity": 2,
                "price": 2500
            },
            {
                "id": 2,
                "product_id": 3,
                "product_name": "米饭",
                "quantity": 1,
                "price": 200
            }
        ]
    }
}
```

**预期失败响应 - 订单不存在**（404）：
```json
{
    "code": 404,
    "msg": "订单不存在"
}
```

---

#### 3.2.8 GET /api/address/list - 获取地址列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": [
        {
            "id": 1,
            "user_id": 3,
            "contact": "张三",
            "phone": "13800000002",
            "detail": "华中师范大学南湖校区",
            "is_default": 1
        }
    ]
}
```

---

#### 3.2.9 POST /api/address/add - 新增地址

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "contact": "李四",
    "phone": "13900000001",
    "detail": "华中师范大学本部校区",
    "isDefault": 1
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "地址添加成功"
}
```

**预期失败响应 - 信息不完整**（400）：
```json
{
    "code": 400,
    "msg": "地址信息不完整"
}
```

---

#### 3.2.10 PUT /api/address/update - 更新地址

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "addressId": 1,
    "contact": "张三",
    "phone": "13800000002",
    "detail": "华中师范大学南湖校区2号楼",
    "isDefault": 1
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "地址更新成功"
}
```

**预期失败响应 - 地址不存在**（404）：
```json
{
    "code": 404,
    "msg": "地址不存在"
}
```

---

#### 3.2.11 DELETE /api/address/delete - 删除地址

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**：

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| addressId | int | 是 | 地址ID |

**请求示例**：`DELETE {{baseUrl}}/api/address/delete?addressId=2`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "地址删除成功"
}
```

**预期失败响应 - 地址不存在**（404）：
```json
{
    "code": 404,
    "msg": "地址不存在"
}
```

---

### 3.3 商家端接口

> 以下接口需商家角色 token（role=1），请求头携带 `Authorization: Bearer {{token}}`

---

#### 3.3.1 POST /api/merchant/order/accept - 商家接单

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "orderId": 30001
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "接单成功"
}
```

**预期失败响应 - 订单状态不允许**（400）：
```json
{
    "code": 400,
    "msg": "当前订单状态不允许接单"
}
```

**预期失败响应 - 无权操作**（403）：
```json
{
    "code": 403,
    "msg": "无权操作该订单"
}
```

---

#### 3.3.2 POST /api/merchant/order/reject - 商家拒单

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "orderId": 30001,
    "reason": "食材不足，无法制作"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "已拒绝订单"
}
```

**预期失败响应 - 订单状态不允许**（400）：
```json
{
    "code": 400,
    "msg": "当前订单状态不允许拒绝"
}
```

> 拒单后会自动恢复库存。

---

#### 3.3.3 GET /api/merchant/order/list - 商家订单列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| status | int | 订单状态筛选 |
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/merchant/order/list?status=1&page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 30001,
                "user_id": 3,
                "username": "user1",
                "merchant_id": 1,
                "address_id": 1,
                "total_price": 5200,
                "status": 1,
                "cancel_reason": null,
                "create_time": "2026-07-08 12:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.3.4 POST /api/merchant/product/add - 新增菜品

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "name": "红烧排骨",
    "categoryId": 2,
    "price": 3800,
    "stock": 50
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "菜品添加成功"
}
```

**预期失败响应 - 信息不完整**（400）：
```json
{
    "code": 400,
    "msg": "菜品信息不完整"
}
```

---

#### 3.3.5 PUT /api/merchant/product/update - 修改菜品

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "productId": 1,
    "name": "宫保鸡丁（大份）",
    "categoryId": 1,
    "price": 3500,
    "stock": 80,
    "status": 1
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "菜品更新成功"
}
```

**预期失败响应 - 菜品不存在**（404）：
```json
{
    "code": 404,
    "msg": "菜品不存在或无权操作"
}
```

---

#### 3.3.6 GET /api/merchant/product/list - 商家菜品列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/merchant/product/list?page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 1,
                "category_id": 1,
                "category_name": "热销推荐",
                "name": "宫保鸡丁",
                "price": 2500,
                "stock": 100,
                "status": 1,
                "create_time": "2026-07-08 10:00:00"
            }
        ],
        "total": 5,
        "page": 1,
        "pageSize": 10
    }
}
```

---

### 3.4 管理端接口

> 以下接口需管理员角色 token（role=2），请求头携带 `Authorization: Bearer {{token}}`

---

#### 3.4.1 GET /api/admin/user/list - 用户列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| keyword | string | 按用户名或手机号搜索 |
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/admin/user/list?keyword=user&page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 3,
                "username": "user1",
                "phone": "138****0002",
                "role": 0,
                "status": 1,
                "create_time": "2026-07-08 10:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.4.2 PUT /api/admin/user/freeze - 冻结/解冻用户

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体 - 冻结**：
```json
{
    "userId": 3,
    "status": 2
}
```

**请求体 - 解冻**：
```json
{
    "userId": 3,
    "status": 1
}
```

**预期成功响应 - 冻结**（200）：
```json
{
    "code": 200,
    "msg": "用户已冻结"
}
```

**预期成功响应 - 解冻**（200）：
```json
{
    "code": 200,
    "msg": "用户已解冻"
}
```

---

#### 3.4.3 GET /api/admin/merchant/list - 商家列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/admin/merchant/list?page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 1,
                "user_id": 2,
                "username": "merchant1",
                "shop_name": "美味餐厅",
                "status": 1,
                "create_time": "2026-07-08 10:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.4.4 POST /api/admin/merchant/approve - 审核商家

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体 - 通过审核**：
```json
{
    "merchantId": 1,
    "status": 1,
    "reason": "资质审核通过"
}
```

**请求体 - 拒绝审核**：
```json
{
    "merchantId": 2,
    "status": 0,
    "reason": "营业执照不合规"
}
```

**预期成功响应 - 通过**（200）：
```json
{
    "code": 200,
    "msg": "商家审核通过"
}
```

**预期成功响应 - 拒绝**（200）：
```json
{
    "code": 200,
    "msg": "商家审核拒绝"
}
```

**预期失败响应 - 商家不存在**（404）：
```json
{
    "code": 404,
    "msg": "商家不存在"
}
```

---

#### 3.4.5 PUT /api/admin/merchant/close - 强制下线商家

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "merchantId": 1
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "商家已关闭，所有菜品已下架"
}
```

> 下线商家时会同时下架该商家所有菜品。

---

#### 3.4.6 GET /api/admin/order/list - 全局订单列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| status | int | 订单状态筛选：-1全部, 0待支付, 1待接单, 2配送中, 3已完成, 4已取消 |
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/admin/order/list?status=0&page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 30001,
                "user_id": 3,
                "username": "user1",
                "merchant_id": 1,
                "merchant_name": "美味餐厅",
                "total_price": 5200,
                "status": 0,
                "cancel_reason": null,
                "create_time": "2026-07-08 12:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

#### 3.4.7 POST /api/admin/order/forceCancel - 强制取消订单

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "orderId": 30001,
    "reason": "用户投诉，商家未按时配送"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "订单已强制取消"
}
```

**预期失败响应 - 已完成订单**（400）：
```json
{
    "code": 400,
    "msg": "已完成订单无法取消"
}
```

**预期失败响应 - 重复取消**（400）：
```json
{
    "code": 400,
    "msg": "订单已处于取消状态"
}
```

> 强制取消后会自动恢复库存并记录审计日志。

---

#### 3.4.8 PUT /api/admin/product/forceDown - 强制下架菜品

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "productId": 1,
    "reason": "食品安全问题"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "菜品已强制下架"
}
```

---

#### 3.4.9 GET /api/admin/category/list - 分类列表

**请求头**：
```
Authorization: Bearer {{token}}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": [
        {
            "id": 1,
            "name": "热销推荐",
            "sort": 1
        },
        {
            "id": 2,
            "name": "主食",
            "sort": 2
        },
        {
            "id": 3,
            "name": "饮品",
            "sort": 3
        },
        {
            "id": 4,
            "name": "小吃",
            "sort": 4
        }
    ]
}
```

---

#### 3.4.10 POST /api/admin/category/add - 添加分类

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "name": "甜点",
    "sort": 5
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "分类添加成功"
}
```

**预期失败响应 - 名称为空**（400）：
```json
{
    "code": 400,
    "msg": "分类名称不能为空"
}
```

---

#### 3.4.11 PUT /api/admin/category/update - 更新分类

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "id": 5,
    "name": "甜品",
    "sort": 5
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "分类更新成功"
}
```

---

#### 3.4.12 DELETE /api/admin/category/delete - 删除分类

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "id": 5
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "分类删除成功"
}
```

**预期失败响应 - 分类下有菜品**（400）：
```json
{
    "code": 400,
    "msg": "该分类下还有 5 个菜品，无法删除"
}
```

---

#### 3.4.13 GET /api/admin/config/list - 获取系统配置

**请求头**：
```
Authorization: Bearer {{token}}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": [
        {
            "id": 1,
            "config_key": "delivery_fee",
            "config_value": "500"
        },
        {
            "id": 2,
            "config_key": "min_order_amount",
            "config_value": "2000"
        }
    ]
}
```

---

#### 3.4.14 POST /api/admin/config/update - 更新系统配置

**请求头**：
```
Authorization: Bearer {{token}}
Content-Type: application/json
```

**请求体**：
```json
{
    "key": "delivery_fee",
    "value": "600"
}
```

**预期成功响应**（200）：
```json
{
    "code": 200,
    "msg": "配置已更新"
}
```

---

#### 3.4.15 GET /api/admin/log/list - 获取审计日志

**请求头**：
```
Authorization: Bearer {{token}}
```

**查询参数**（均为可选）：

| 参数 | 类型 | 说明 |
|------|------|------|
| page | int | 页码，默认 1 |
| pageSize | int | 每页数量，默认 20 |

**请求示例**：`GET {{baseUrl}}/api/admin/log/list?page=1&pageSize=10`

**预期成功响应**（200）：
```json
{
    "code": 200,
    "data": {
        "list": [
            {
                "id": 1,
                "operator_id": 1,
                "module": "order",
                "action": "force_cancel",
                "detail": "取消订单 #30001: 用户投诉，商家未按时配送",
                "create_time": "2026-07-08 14:00:00"
            }
        ],
        "total": 1,
        "page": 1,
        "pageSize": 10
    }
}
```

---

## 4. 测试场景

### 4.1 正常流程：完整下单流程

按照以下顺序执行，验证核心业务链路：

| 步骤 | 操作 | 接口 | 关键验证 |
|------|------|------|----------|
| 1 | 注册新用户 | POST /api/register | code=200 |
| 2 | 用户登录 | POST /api/login | 获取 token，自动设置环境变量 |
| 3 | 添加收货地址 | POST /api/address/add | code=200 |
| 4 | 浏览商家列表 | GET /api/merchant/list | 返回营业中的商家 |
| 5 | 浏览菜品列表 | GET /api/product/list | 返回上架的菜品 |
| 6 | 创建订单 | POST /api/order/create | 获取 orderId 和 totalPrice |
| 7 | 查看订单列表 | GET /api/order/list | 订单状态为 0（待支付） |
| 8 | 模拟支付 | POST /api/pay/mock | code=200，订单状态变为 1 |
| 9 | 查看订单详情 | GET /api/order/detail | 状态为 1（待接单） |
| 10 | 商家登录 | POST /api/login（merchant1） | 获取商家 token |
| 11 | 商家查看订单 | GET /api/merchant/order/list | 能看到待接单订单 |
| 12 | 商家接单 | POST /api/merchant/order/accept | code=200，订单状态变为 2 |
| 13 | 用户查看订单 | GET /api/order/detail | 状态为 2（配送中） |

### 4.2 异常流程测试

#### 4.2.1 重复注册
- **操作**：使用已存在的用户名再次注册
- **接口**：POST /api/register
- **请求体**：`{"username": "admin", "password": "123456", "phone": "13800000099"}`
- **预期**：code=400, msg="用户名已存在"

#### 4.2.2 密码错误登录
- **操作**：使用错误密码登录
- **接口**：POST /api/login
- **请求体**：`{"username": "admin", "password": "wrongpassword"}`
- **预期**：code=400, msg="用户名或密码错误"

#### 4.2.3 无 Token 访问受保护接口
- **操作**：不带 Authorization 头访问用户端接口
- **接口**：GET /api/user/info
- **预期**：HTTP 401, message="Missing Authorization header"

#### 4.2.4 无效 Token
- **操作**：携带无效 Token 访问
- **接口**：GET /api/user/info
- **请求头**：`Authorization: Bearer invalid_token_string`
- **预期**：HTTP 401, message="Invalid token: ..."

#### 4.2.5 越权访问 - 普通用户访问管理端
- **操作**：使用普通用户 token 调用管理端接口
- **接口**：GET /api/admin/user/list
- **请求头**：`Authorization: Bearer {{user_token}}`
- **预期**：HTTP 403, message="Insufficient permissions"

#### 4.2.6 越权访问 - 普通用户访问商家端
- **操作**：使用普通用户 token 调用商家端接口
- **接口**：POST /api/merchant/order/accept
- **请求头**：`Authorization: Bearer {{user_token}}`
- **预期**：HTTP 403, message="Insufficient permissions"

#### 4.2.7 库存不足下单
- **操作**：下单时购买数量超过库存
- **接口**：POST /api/order/create
- **请求体**：`{"merchantId": 1, "addressId": 1, "items": [{"productId": 1, "quantity": 9999}]}`
- **预期**：code=400, msg 包含 "库存不足"

#### 4.2.8 重复支付
- **操作**：对已支付的订单再次支付
- **接口**：POST /api/pay/mock
- **请求体**：`{"orderId": 已支付的订单ID}`
- **预期**：code=400, msg="订单状态不允许支付"

#### 4.2.9 支付他人订单
- **操作**：使用用户 A 的 token 支付用户 B 的订单
- **接口**：POST /api/pay/mock
- **预期**：code=403, msg="无权操作该订单"

#### 4.2.10 商家操作其他商家订单
- **操作**：商家 A 尝试接单商家 B 的订单
- **接口**：POST /api/merchant/order/accept
- **预期**：code=403, msg="无权操作该订单"

### 4.3 管理流程测试

#### 4.3.1 冻结用户后无法登录
- **步骤1**：管理员冻结用户 → PUT /api/admin/user/freeze `{"userId": 3, "status": 2}`
- **步骤2**：被冻结用户尝试登录 → POST /api/login `{"username": "user1", "password": "123456"}`
- **预期**：步骤1 code=200, 步骤2 code=403, msg="账号已被冻结或未激活"
- **步骤3**：管理员解冻用户 → PUT /api/admin/user/freeze `{"userId": 3, "status": 1}`
- **步骤4**：用户重新登录 → 预期 code=200

#### 4.3.2 强制取消订单后库存恢复
- **步骤1**：用户下单 → POST /api/order/create，记录产品库存
- **步骤2**：管理员强制取消 → POST /api/admin/order/forceCancel `{"orderId": xxx, "reason": "测试"}`
- **步骤3**：查看菜品库存 → 验证库存已恢复到下单前的值
- **预期**：取消后库存增加，订单状态变为 4

#### 4.3.3 删除有菜品的分类被拒绝
- **操作**：尝试删除分类ID=1（"热销推荐"，该分类下有菜品）
- **接口**：DELETE /api/admin/category/delete
- **请求体**：`{"id": 1}`
- **预期**：code=400, msg="该分类下还有 N 个菜品，无法删除"

#### 4.3.4 强制下线商家后菜品下架
- **步骤1**：管理员下线商家 → PUT /api/admin/merchant/close `{"merchantId": 1}`
- **步骤2**：浏览菜品列表 → GET /api/product/list?merchantId=1
- **预期**：步骤1 code=200, 步骤2 该商家所有菜品 status=0

#### 4.3.5 审计日志记录
- **步骤1**：执行管理员操作（如强制取消订单）
- **步骤2**：查看审计日志 → GET /api/admin/log/list
- **预期**：日志中包含对应操作的记录

---

## 5. 订单状态流转图

```
[创建订单] ──→ status=0 (待支付)
                   │
              [用户支付] ──→ status=1 (待接单)
                               │
                    ┌──────────┴──────────┐
               [商家接单]            [商家拒单] ──→ status=4 (已取消)
                    │                       (库存恢复)
              status=2 (配送中)
                    │
              [确认完成] ──→ status=3 (已完成)


管理员可强制取消 status=0,1,2 的订单 ──→ status=4 (库存恢复)
```

## 6. 响应码说明

| code | 含义 |
|------|------|
| 200 | 成功 |
| 400 | 请求参数错误 / 业务逻辑错误 |
| 401 | 未认证（Token 缺失或无效） |
| 403 | 无权限（角色不匹配 / 账号被冻结） |
| 404 | 资源不存在 |
| 500 | 服务器内部错误 |

## 7. 金额说明

所有金额字段（price、total_price）均以**分**为单位存储和传输：
- 2500 表示 25.00 元
- 5200 表示 52.00 元
- 200 表示 2.00 元

前端展示时需除以 100 并格式化为两位小数。
