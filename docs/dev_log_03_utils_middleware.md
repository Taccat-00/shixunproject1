# 开发记录 03 - 通用工具与中间件实现

**时间**: 2026-07-08

## 变更摘要

### 1. JWT 工具 (src/utils/jwt_utils.h / jwt_utils.cpp)

基于 OpenSSL HMAC-SHA256 的 JWT 实现，提供以下功能：

- `generateToken(userId, role, secret, expireSeconds)` — 生成 JWT token
  - Header: `{"alg":"HS256","typ":"JWT"}`
  - Payload: `{"userId": xxx, "role": xxx, "exp": xxx, "iat": xxx}`
  - 使用 Base64 URL-safe 编码（替换 `+/=` 为 `-_`）
  - 使用 HMAC-SHA256 签名

- `verifyToken(token, secret)` — 验证并解析 JWT token
  - 返回 `{"valid": true/false, "userId": xxx, "role": xxx}` 或 `{"valid": false, "error": "..."}`
  - 校验步骤：格式验证 → 签名验证 → 过期时间检查

私有辅助方法：
- `base64UrlEncode` — OpenSSL BIO base64 编码后转为 URL-safe
- `base64UrlDecode` — 反向解码
- `hmacSha256` — 基于 OpenSSL HMAC 函数
- `jsonToString` — JSON 对象压缩为字符串

### 2. 密码加密工具 (src/utils/crypto_utils.h / crypto_utils.cpp)

基于 SHA-256 + 盐值的密码哈希实现：

- `hashPassword(password)` — 生成密码哈希
  - 使用 OpenSSL RAND_bytes 生成 16 字节随机盐值
  - 计算 SHA256(salt + password)
  - 返回格式：`$2b$12$<base64_salt>$<hex_hash>`

- `verifyPassword(password, hash)` — 验证密码
  - 从存储的 hash 中提取盐值，重新计算并比较

### 3. 订单号生成工具 (src/utils/order_utils.h / order_utils.cpp)

- `generateOrderId(userId)` — 生成唯一订单号
  - 格式：13位毫秒时间戳 × 10^8 + 4位随机数 × 10^4 + 用户ID后4位
  - 时间戳通过 `std::chrono::system_clock` 获取
  - 随机数使用 `std::random_device` + `std::mt19937` 生成

### 4. 鉴权中间件 (src/middleware/auth_middleware.h / auth_middleware.cpp)

HTTP 请求鉴权中间件，提供以下静态方法：

- `JWT_SECRET` = `"TakeAwayPlatform2025SecretKey"`

- `authenticate(req, res)` — 基础认证（仅验证 token 有效性）
  - 从 `Authorization: Bearer <token>` 头提取 token → 调用 JwtUtils::verifyToken
  - 失败返回 401

- `requireAdmin(req, res)` — 管理员认证（role == 2）
- `requireMerchant(req, res)` — 商家认证（role == 1）
- `requireUser(req, res)` — 用户认证（role == 0）
  - 权限不足返回 403

私有方法 `checkAuth(req, res, requiredRole)` 统一处理认证逻辑：
  - requiredRole = -1 表示不检查角色（仅认证）

### 5. 依赖说明

- 所有工具类使用 OpenSSL（ssl、crypto）和 jsoncpp
- CMakeLists.txt 已包含 `${SOURCE_DIR}/utils`、`${SOURCE_DIR}/middleware` 头文件路径
- `file(GLOB_RECURSE)` 已扫描 `src/utils/*.cpp` 和 `src/middleware/*.cpp`
- OpenSSL 和 crypto 库已在 CMakeLists.txt 中链接
