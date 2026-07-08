# Tasks

- [x] Task 1: 数据库初始化脚本与基础框架调整
  - [x] SubTask 1.1: 创建 `sql/init.sql` 建表脚本（user, merchant, category, product, address, orders, order_item, system_config）
  - [x] SubTask 1.2: 创建 `sql/seed.sql` 测试种子数据脚本（示例用户、商家、分类、菜品、地址）
  - [x] SubTask 1.3: 修改 `CMakeLists.txt` 补充新源文件目录和 OpenSSL 链接
  - [x] SubTask 1.4: 创建 `./docs/` 目录，生成第一个开发记录文档

- [x] Task 2: 数据访问层（DAO）实现
  - [x] SubTask 2.1: 创建 `src/dao/` 目录，实现 `user_dao.h/cpp`（用户CRUD）
  - [x] SubTask 2.2: 实现 `merchant_dao.h/cpp`（商家CRUD）
  - [x] SubTask 2.3: 实现 `product_dao.h/cpp`（菜品CRUD，含分页查询、批量更新）
  - [x] SubTask 2.4: 实现 `order_dao.h/cpp`（订单CRUD，含事务操作）
  - [x] SubTask 2.5: 实现 `address_dao.h/cpp`（地址CRUD）
  - [x] SubTask 2.6: 实现 `category_dao.h/cpp`（分类CRUD，含关联校验）
  - [x] SubTask 2.7: 生成开发记录文档

- [x] Task 3: 通用工具与中间件实现
  - [x] SubTask 3.1: 创建 `src/utils/` 目录（移动已有 json_utils.cpp），实现 `jwt_utils.h/cpp`（JWT 生成与解析，HMAC-SHA256）
  - [x] SubTask 3.2: 实现 `crypto_utils.h/cpp`（bcrypt 密码哈希封装，基于 OpenSSL）
  - [x] SubTask 3.3: 实现 `order_utils.h/cpp`（订单号生成：时间戳+随机数+用户ID后四位）
  - [x] SubTask 3.4: 创建 `src/middleware/`，实现 `auth_middleware.h/cpp`（JWT 鉴权 + RBAC 角色校验）
  - [x] SubTask 3.5: 生成开发记录文档

- [x] Task 4: 业务服务层（Service）实现
  - [x] SubTask 4.1: 创建 `src/service/` 目录，实现 `user_service.h/cpp`（注册、登录、个人信息）
  - [x] SubTask 4.2: 实现 `product_service.h/cpp`（菜品列表查询）
  - [x] SubTask 4.3: 实现 `order_service.h/cpp`（创建订单含事务+防超卖、模拟支付、订单列表）
  - [x] SubTask 4.4: 实现 `address_service.h/cpp`（地址管理）
  - [x] SubTask 4.5: 实现 `merchant_service.h/cpp`（接单、拒单、菜品管理、订单列表）
  - [x] SubTask 4.6: 实现 `admin_service.h/cpp`（商家审核、用户管理、全局订单、分类管理、系统配置）
  - [x] SubTask 4.7: 生成开发记录文档

- [x] Task 5: 控制器层（Controller）与路由注册
  - [x] SubTask 5.1: 创建 `src/controller/` 目录，实现 `user_controller.h/cpp`（/api/login, /api/register, /api/user/info）
  - [x] SubTask 5.2: 实现 `product_controller.h/cpp`（/api/product/list, /api/product/search）
  - [x] SubTask 5.3: 实现 `order_controller.h/cpp`（/api/order/create, /api/pay/mock, /api/order/list）
  - [x] SubTask 5.4: 实现 `address_controller.h/cpp`（/api/address/list, /api/address/add, /api/address/update, /api/address/delete）
  - [x] SubTask 5.5: 实现 `merchant_controller.h/cpp`（/api/merchant/order/*, /api/merchant/product/*）
  - [x] SubTask 5.6: 实现 `admin_controller.h/cpp`（/api/admin/*）
  - [x] SubTask 5.7: 重写 `rest_server.cpp` 的 `setup_routes()`，注册所有业务路由，集成鉴权中间件
  - [x] SubTask 5.8: 生成开发记录文档

- [x] Task 6: 配置文件与路径调整
  - [x] SubTask 6.1: 更新 `config/config.json` 适配 `/opt/TakeAwayPlatform/` 部署路径
  - [x] SubTask 6.2: 更新 `src/main.cpp` 和 `rest_server.cpp` 中的路径配置
  - [x] SubTask 6.3: 更新 `CMakeLists.txt` 安装规则确保部署到 `/opt/TakeAwayPlatform/`
  - [x] SubTask 6.4: 生成开发记录文档

- [ ] Task 7: 编译构建与部署
  - [ ] SubTask 7.1: 清理 build 目录，重新 cmake && make 编译项目
  - [ ] SubTask 7.2: 修复编译错误
  - [ ] SubTask 7.3: 执行数据库初始化（运行 init.sql 和 seed.sql）
  - [ ] SubTask 7.4: 部署到 `/opt/TakeAwayPlatform/`
  - [ ] SubTask 7.5: 生成开发记录文档

- [ ] Task 8: 测试方案与 Postman 测试
  - [ ] SubTask 8.1: 创建 `docs/testing_guide.md` 完整测试方案文档
  - [ ] SubTask 8.2: 导出 Postman Collection JSON 文件放到 `docs/postman_collection.json`
  - [ ] SubTask 8.3: 生成最终开发记录文档

# Task Dependencies
- [Task 2] depends on [Task 1]（数据库表就绪后实现 DAO）
- [Task 3] depends on [Task 1]（需要基础结构和 CMakeLists 就绪）
- [Task 4] depends on [Task 2] and [Task 3]（Service 依赖 DAO 和工具类）
- [Task 5] depends on [Task 3] and [Task 4]（Controller 依赖 Service 和中间件）
- [Task 6] depends on [Task 5]（路径调整依赖代码结构确定）
- [Task 7] depends on [Task 6]（编译部署依赖完整代码）
- [Task 8] depends on [Task 7]（测试依赖系统部署运行）
- [Task 2] and [Task 3] 可并行执行
