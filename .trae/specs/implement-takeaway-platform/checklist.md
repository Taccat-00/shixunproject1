# Checklist

## 数据库
- [ ] `sql/init.sql` 包含所有 8 张表的建表语句（user, merchant, category, product, address, orders, order_item, system_config）
- [ ] `sql/seed.sql` 包含至少一个用户、一个商家、一个分类、一个菜品、一个地址的测试数据
- [ ] 数据库 `TakeAwayDatabase` 存在且表结构正确

## DAO 层
- [ ] `user_dao` 实现 findByUsername、findById、insert、updateStatus 方法
- [ ] `merchant_dao` 实现 findById、findByUserId、insert、updateStatus、findAll 方法
- [ ] `product_dao` 实现 findById、findByMerchant、findByCategory、insert、update、updateStatus、findAll 方法
- [ ] `order_dao` 实现 findById、create（事务）、updateStatus、findByUser、findByMerchant、findAll 方法
- [ ] `address_dao` 实现 findByUser、insert、update、delete、setDefault 方法
- [ ] `category_dao` 实现 findAll、insert、update、delete、countProductByCategory 方法

## 工具与中间件
- [ ] `jwt_utils` 实现 generateToken（含 userId, role, exp）和 verifyToken 方法
- [ ] `crypto_utils` 实现 hashPassword（bcrypt）和 verifyPassword 方法
- [ ] `order_utils` 实现 generateOrderId（时间戳+随机数+用户ID后四位）
- [ ] `auth_middleware` 实现 userAuth（验证 Token）和 adminAuth（验证管理员角色）、merchantAuth（验证商家角色）

## Service 层
- [ ] `user_service` 实现 register（校验唯一性、bcrypt 加密）、login（密码验证、JWT 签发、冻结检查）、getUserInfo（手机号脱敏）
- [ ] `product_service` 实现 getProductList（按商家/分类筛选）
- [ ] `order_service` 实现 createOrder（事务+SELECT FOR UPDATE+库存扣减）、mockPay（状态校验）、getOrderList
- [ ] `address_service` 实现 getList、add、update、delete、setDefault
- [ ] `merchant_service` 实现 acceptOrder（权限校验+状态校验）、rejectOrder（恢复库存）、updateProduct、getOrderList
- [ ] `admin_service` 实现 approveMerchant、freezeUser、forceCancelOrder（恢复库存+退款）、forceDownProduct、manageCategory（关联校验）、getConfig/updateConfig、getLogList

## Controller 层与路由
- [ ] 登录注册：POST /api/login, POST /api/register, GET /api/user/info
- [ ] 菜品浏览：GET /api/product/list, GET /api/merchant/list
- [ ] 订单：POST /api/order/create, POST /api/pay/mock, GET /api/order/list, GET /api/order/detail
- [ ] 地址：GET /api/address/list, POST /api/address/add, PUT /api/address/update, DELETE /api/address/delete
- [ ] 商家端：POST /api/merchant/order/accept, POST /api/merchant/order/reject, GET /api/merchant/order/list, PUT /api/merchant/product/update, POST /api/merchant/product/add
- [ ] 管理端：POST /api/admin/merchant/approve, PUT /api/admin/user/freeze, GET /api/admin/user/list, POST /api/admin/order/forceCancel, GET /api/admin/order/list, PUT /api/admin/product/forceDown, GET/POST/PUT/DELETE /api/admin/category/*, GET/POST /api/admin/config/*, GET /api/admin/log/list
- [ ] 旧示例路由（/menu, /order）已被替换

## 配置与部署
- [ ] `config.json` 指向 `/opt/TakeAwayPlatform/config/config.json`
- [ ] CMakeLists.txt 编译通过且可执行文件输出到正确路径
- [ ] 项目可成功部署到 `/opt/TakeAwayPlatform/`

## 测试方案
- [ ] `docs/testing_guide.md` 包含完整的 Postman 测试方案
- [ ] Postman Collection JSON 文件包含所有接口的测试用例
- [ ] 测试方案覆盖正常流程和异常流程
