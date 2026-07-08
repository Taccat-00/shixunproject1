#include <iostream>
#include <thread>
#include <future>

#include "rest_server.h"
#include "user_controller.h"
#include "product_controller.h"
#include "order_controller.h"
#include "address_controller.h"
#include "merchant_controller.h"
#include "admin_controller.h"


namespace TakeAwayPlatform
{
    RestServer::RestServer(const std::string& configPath) : threadPool(std::thread::hardware_concurrency()) 
    {
        std::cout << "RestServer starting." << std::endl;
        std::cout.flush();
        logger.info("RestServer::RestServer starting");

        Json::Value config = load_config(configPath);

        std::cout << "RestServer load config success." << std::endl;
        std::cout.flush();
        
        // 初始化数据库连接池
        init_db_pool(config["database"]);

        std::cout << "RestServer instance created." << std::endl;
        std::cout.flush();
    }

    RestServer::~RestServer() 
    {
        stop();
    }

    void RestServer::start(int port) 
    {
        if (isRunning) {
            std::cerr << "Server is already running." << std::endl;
            std::cout.flush();
            return;
        }
        
        isRunning = true;
        stopRequested = false;
        
        // 成员变量保存线程
        serverThread = std::thread([this, port] {
            this->run_server(port);
        });
        
        std::cout << "Server starting on port " << port << "..." << std::endl;
        std::cout.flush();
    }

    void RestServer::run_server(int port) 
    {
        try 
        {
            // 设置路由
            setup_routes();
            
            std::cout << "HTTP server listening on port " << port << std::endl;
            std::cout.flush();

            if (!server.listen("0.0.0.0", port)) {
        std::cerr << "Failed to start server on port " << port << std::endl;
            }
            
            std::cout << "HTTP server exited listen loop." << std::endl;
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "Server error in worker thread: " << e.what() << std::endl;
            std::cout.flush();
        }
        
        // 服务器已停止，更新状态
        isRunning = false;
        
        // 通知等待的线程
        stopCv.notify_one();
        std::cout << "Server worker thread exiting." << std::endl;
        std::cout.flush();
    }

    void RestServer::stop() 
    {
        if (!isRunning) {
            std::cout << "Server already stop." << std::endl;
            std::cout.flush();
            return;
        }
        
        std::cout << "Requesting server stop..." << std::endl;
        std::cout.flush();
        stopRequested = true;
        
        // 通知服务器停止
        server.stop();
        
        // 等待服务器实际停止
        std::unique_lock<std::mutex> lock(stopMtx);
        if (stopCv.wait_for(lock, std::chrono::seconds(5), [this] {
            return !isRunning;
        }))
        {
            if (serverThread.joinable()) 
            {
        serverThread.join();
            }

            std::cout << "Server stopped successfully." << std::endl;
            std::cout.flush();
        } 
        else 
        {
            std::cerr << "Warning: Server did not stop within timeout." << std::endl;
            std::cout.flush();

            if (serverThread.joinable()) 
            {
        serverThread.detach(); // 最后手段，避免死锁
            }
        }

        // 清理数据库连接池
        std::lock_guard<std::mutex> dbLock(dbPoolMutex);
        while (!dbPool.empty()) {
            dbPool.pop();
        }
    }

    bool RestServer::is_running() const 
    { 
        return isRunning;
    }

    void RestServer::init_db_pool(const Json::Value& config) 
    {
        std::cout << "host: " << config["host"].asString() << std::endl;
        std::cout << "port: " << config["port"].asInt() << std::endl;
        std::cout << "user: " << config["user"].asString() << std::endl;
        std::cout << "password: " << config["password"].asString() << std::endl;
        std::cout << "name: " << config["name"].asString() << std::endl;
        std::cout.flush();
        
        int pool_size = config.get("pool_size", 10).asInt();

        dbConfig.push_back({
            config["host"].asString(),
            config["port"].asInt(),
            config["user"].asString(),
            config["password"].asString(),
            config["name"].asString()
        });

        for (int index = 0; index < pool_size; ++index) {
            dbPool.push(create_db_handler());
        }
    }

    std::unique_ptr<DatabaseHandler> RestServer::create_db_handler() 
    {
        return std::make_unique<DatabaseHandler>(dbConfig[0]);
    }

    std::unique_ptr<DatabaseHandler> RestServer::acquire_db_handler() 
    {
        std::lock_guard<std::mutex> lock(dbPoolMutex);
        if (dbPool.empty()) {
            return create_db_handler();
        }
        
        auto handler = std::move(dbPool.front());
        dbPool.pop();
        return handler;
    }

    void RestServer::release_db_handler(std::unique_ptr<DatabaseHandler> handler) 
    {
        std::lock_guard<std::mutex> lock(dbPoolMutex);
        dbPool.push(std::move(handler));
    }

    void RestServer::setup_routes() 
    {
        // 健康检查（公开）
        server.Get("/", [](const httplib::Request&, httplib::Response& res) {
            res.set_content("TakeAwayPlatform is running!", "text/plain");
        });
        
        server.Get("/health", [this](const httplib::Request&, httplib::Response& res) {
            if (this->is_running() && !this->stopRequested) {
        res.set_content("OK", "text/plain");
            } else {
        res.set_content("SHUTTING_DOWN", "text/plain");
        res.status = 503;
            }
        });

        // ==================== 用户端（公开） ====================
        // 用户注册
        server.Post("/api/register", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
        UserController controller(db_handler.get());
        controller.handleRegister(req, res);
            } catch (const std::exception& e) {
        Json::Value err;
        err["code"] = 500;
        err["msg"] = std::string("服务器内部错误: ") + e.what();
        res.set_content(err.toStyledString(), "application/json");
            }
            release_db_handler(std::move(db_handler));
        });

        // 用户登录
        server.Post("/api/login", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            UserController controller(db_handler.get());
            controller.handleLogin(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // ==================== 用户端（需登录） ====================
        // 获取个人信息
        server.Get("/api/user/info", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            UserController controller(db_handler.get());
            controller.handleGetUserInfo(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 获取菜品列表
        server.Get("/api/product/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            ProductController controller(db_handler.get());
            controller.handleGetProductList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 获取商家列表
        server.Get("/api/merchant/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            ProductController controller(db_handler.get());
            controller.handleGetMerchantList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 创建订单
        server.Post("/api/order/create", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            OrderController controller(db_handler.get());
            controller.handleCreateOrder(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 模拟支付
        server.Post("/api/pay/mock", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            OrderController controller(db_handler.get());
            controller.handleMockPay(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 获取订单列表
        server.Get("/api/order/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            OrderController controller(db_handler.get());
            controller.handleGetOrderList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 获取订单详情
        server.Get("/api/order/detail", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            OrderController controller(db_handler.get());
            controller.handleGetOrderDetail(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 获取地址列表
        server.Get("/api/address/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AddressController controller(db_handler.get());
            controller.handleGetList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 新增地址
        server.Post("/api/address/add", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AddressController controller(db_handler.get());
            controller.handleAdd(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 更新地址
        server.Put("/api/address/update", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AddressController controller(db_handler.get());
            controller.handleUpdate(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 删除地址
        server.Delete("/api/address/delete", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AddressController controller(db_handler.get());
            controller.handleDelete(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // ==================== 商家端（需商家角色） ====================
        // 商家接单
        server.Post("/api/merchant/order/accept", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleAcceptOrder(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 商家拒单
        server.Post("/api/merchant/order/reject", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleRejectOrder(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 商家订单列表
        server.Get("/api/merchant/order/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleGetOrderList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 商家修改菜品
        server.Put("/api/merchant/product/update", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleUpdateProduct(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 商家新增菜品
        server.Post("/api/merchant/product/add", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleAddProduct(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 商家菜品列表
        server.Get("/api/merchant/product/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            MerchantController controller(db_handler.get());
            controller.handleGetProductList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // ==================== 管理端（需管理员角色） ====================
        // 审核商家
        server.Post("/api/admin/merchant/approve", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleApproveMerchant(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 管理员获取商家列表
        server.Get("/api/admin/merchant/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetMerchantList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 强制下线商家
        server.Put("/api/admin/merchant/close", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleCloseMerchant(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 管理员获取用户列表
        server.Get("/api/admin/user/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetUserList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 冻结/解冻用户
        server.Put("/api/admin/user/freeze", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleFreezeUser(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 管理员获取订单列表
        server.Get("/api/admin/order/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetOrderList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 强制取消订单
        server.Post("/api/admin/order/forceCancel", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleForceCancelOrder(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 强制下架菜品
        server.Put("/api/admin/product/forceDown", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleForceDownProduct(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 分类管理
        server.Get("/api/admin/category/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetCategoryList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        server.Post("/api/admin/category/add", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleAddCategory(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        server.Put("/api/admin/category/update", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleUpdateCategory(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        server.Delete("/api/admin/category/delete", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleDeleteCategory(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 系统配置
        server.Get("/api/admin/config/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetConfigList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        server.Post("/api/admin/config/update", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleUpdateConfig(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });

        // 审计日志
        server.Get("/api/admin/log/list", [this](const httplib::Request& req, httplib::Response& res) {
            auto db_handler = acquire_db_handler();
            try {
            AdminController controller(db_handler.get());
            controller.handleGetLogList(req, res);
        } catch (const std::exception& e) {
            Json::Value err;
            err["code"] = 500;
            err["msg"] = std::string("服务器内部错误: ") + e.what();
            res.set_content(err.toStyledString(), "application/json");
        }
        release_db_handler(std::move(db_handler));
        });
    }

    Json::Value RestServer::parse_json(const std::string& jsonStr) 
    {
        Json::Value root;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream json_stream(jsonStr);
        
        if (!Json::parseFromStream(builder, json_stream, &root, &errors)) 
        {
            throw std::runtime_error("JSON parse error: " + errors);
        }

        return root;
    }
}