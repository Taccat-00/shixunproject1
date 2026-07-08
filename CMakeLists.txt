cmake_minimum_required(VERSION 3.12)
project(TakeAwayPlatform)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置项目目录
set(PROJECT_ROOT ${CMAKE_SOURCE_DIR})
set(SOURCE_DIR ${PROJECT_ROOT}/src)
set(INCLUDE_DIR ${PROJECT_ROOT}/include)
set(CONFIG_DIR ${PROJECT_ROOT}/config)

# 设置头文件路径
include_directories(
    ${INCLUDE_DIR}
    ${SOURCE_DIR}/database
    ${SOURCE_DIR}/http
    ${SOURCE_DIR}/dao
    ${SOURCE_DIR}/service
    ${SOURCE_DIR}/controller
    ${SOURCE_DIR}/middleware
    ${SOURCE_DIR}/utils
)

# 添加 cpp-httplib
set(CPP_HTTPLIB_INCLUDE_DIR ${PROJECT_ROOT}/lib/cpp-httplib/include)
include_directories(${CPP_HTTPLIB_INCLUDE_DIR})

# 添加 MySQL Connector
set(MYSQL_CONNECTOR_ROOT ${PROJECT_ROOT}/lib/mysql-connector)
include_directories(
    ${MYSQL_CONNECTOR_ROOT}/include
    ${MYSQL_CONNECTOR_ROOT}/include/jdbc
    ${MYSQL_CONNECTOR_ROOT}/include/mysqlx
)

# 添加 JSONCPP
set(JSONCPP_ROOT ${PROJECT_ROOT}/lib/jsoncpp)
include_directories(${JSONCPP_ROOT}/src/include)

# 添加 JSONCPP 源文件
file(GLOB_RECURSE JSONCPP_SOURCES
    ${JSONCPP_ROOT}/src/src/lib_json/*.cpp
    ${JSONCPP_ROOT}/src/src/lib_json/*.h
)

# 创建 JSONCPP 静态库
add_library(jsoncpp_lib STATIC ${JSONCPP_SOURCES})

# 添加 MySQL Connector 库路径
# link_directories(${MYSQL_CONNECTOR_ROOT}/lib)
# 优化MySQL connector 库文件路径
link_directories(/opt/TakeAwayPlatform/bin/lib)


# 添加源文件
file(GLOB_RECURSE SOURCES 
    ${SOURCE_DIR}/*.cpp
    ${SOURCE_DIR}/utils/*.cpp
    ${SOURCE_DIR}/dao/*.cpp
    ${SOURCE_DIR}/service/*.cpp
    ${SOURCE_DIR}/controller/*.cpp
    ${SOURCE_DIR}/middleware/*.cpp
    ${SOURCE_DIR}/*.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接库
target_link_libraries(${PROJECT_NAME}
    PRIVATE 
        jsoncpp_lib  # 链接 JSONCPP 库
        mysqlcppconn8
        mysqlcppconn
        ssl
        crypto
        z
        pthread     # 链接 cpp-httplib 所需的 pthread 库
)

# 设置运行时库路径
set(CMAKE_INSTALL_RPATH "/opt/TakeAwayPlatform/bin/lib")
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)

# 安装可执行文件
install(TARGETS ${PROJECT_NAME} DESTINATION /opt/TakeAwayPlatform/bin)

# 安装配置文件
install(DIRECTORY ${CONFIG_DIR}/ DESTINATION /opt/TakeAwayPlatform/config)

# 安装 SQL 脚本
install(DIRECTORY ${PROJECT_ROOT}/sql/ DESTINATION /opt/TakeAwayPlatform/sql)

# 安装 MySQL Connector 库文件
install(DIRECTORY ${MYSQL_CONNECTOR_ROOT}/lib/ DESTINATION /opt/TakeAwayPlatform/bin/lib
    PATTERN "private" EXCLUDE
    PATTERN "plugin" EXCLUDE
    PATTERN "*.a" EXCLUDE
)

# 创建日志目录
install(CODE "file(MAKE_DIRECTORY /opt/TakeAwayPlatform/logs)")