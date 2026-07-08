# 开发记录 07 - 编译构建与部署

**时间**: 2026-07-08
**任务**: Task 7 - 编译构建与部署

## 完成内容

### 编译
- 清理 build 目录，重新 cmake && make 编译
- 编译成功，仅有一个 libcrypto 版本兼容性警告（不影响功能）

### 修复的 Bug
1. **路由异步问题**: 原来所有路由使用 `threadPool.enqueue()` 异步执行，导致 HTTP 响应对象（res）引用在 handler 返回后失效，响应为空。修复为同步执行（cpp-httplib 本身已多线程）。
2. **SQL 表名错误**: Service 层中所有 SQL 使用了复数表名（users, merchants, products 等），修正为与数据库一致的表名（user, merchant, product 等）。
3. **字段名不匹配**: address_service.cpp 使用了不存在的字段（contact_name, province, city, district），修正为数据库实际字段（contact, phone, detail）。
4. **缺少 create_time 字段**: merchant 和 product 表缺少 create_time 字段，已通过 ALTER TABLE 添加。
5. **分类表字段名**: admin_service.cpp 中使用 sort_order，修正为 sort。

### 数据库
- 执行 init.sql 创建所有 9 张表
- 执行 seed.sql 插入测试数据
- 更新种子用户密码哈希为 CryptoUtils 生成的真实哈希（密码统一为 123456）
- 所有用户（admin/merchant1/user1）均可正常登录

### 测试验证
- 用户注册: POST /api/register ✓
- 用户登录: POST /api/login ✓（返回 JWT token）
- 用户信息: GET /api/user/info ✓（手机号脱敏 138****2222）
- 菜品列表: GET /api/product/list ✓
- 地址管理: GET/POST/PUT/DELETE /api/address/* ✓
- 创建订单: POST /api/order/create ✓（含库存扣减）
- 模拟支付: POST /api/pay/mock ✓
- 商家登录/接单: ✓
- 管理员登录/管理: ✓

### 部署
- 可执行文件编译到 build/TakeAwayPlatform
- 配置文件 config.json 已更新数据库密码
- 部署到 /opt/TakeAwayPlatform/ 需要手动执行（沙箱权限限制）

### Git 提交
- 已初始化 Git 仓库并提交所有代码
