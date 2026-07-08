# 开发记录 06 - 配置文件与路径调整

**时间**: 2026-07-08
**任务**: Task 6 - 配置文件与路径调整

## 修改内容

### CMakeLists.txt
- 更新 `CMAKE_INSTALL_RPATH` 为 `/opt/TakeAwayPlatform/bin/lib`
- 添加可执行文件安装规则：`install(TARGETS ... DESTINATION /opt/TakeAwayPlatform/bin)`
- 添加 SQL 脚本安装规则：`install(DIRECTORY sql/ ... DESTINATION /opt/TakeAwayPlatform/sql)`
- 添加 MySQL Connector 库文件安装规则（排除 private、plugin、static 库）
- 添加日志目录创建规则

### config/config.json
- 数据库配置保持 `127.0.0.1:3306`，数据库名 `TakeAwayDatabase`
- 服务端口 `9090`，线程池大小 `8`
- 路径配置通过 main.cpp 中的硬编码 `/opt/TakeAwayPlatform/config/config.json` 指定

## 关键决策
- 部署目录统一为 `/opt/TakeAwayPlatform/`
- MySQL Connector 库文件部署到 `/opt/TakeAwayPlatform/bin/lib/`
