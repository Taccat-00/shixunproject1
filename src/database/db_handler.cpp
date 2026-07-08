#include <iostream>
#include <sstream>

#include "db_handler.h"


namespace TakeAwayPlatform
{
    DatabaseHandler::DatabaseHandler(const DBConfig& config)
    {
        driver = sql::mysql::get_mysql_driver_instance();
        connect(config);
    }

    Json::Value DatabaseHandler::query(const std::string& sql) 
    {
        if (!conn || conn->isClosed()) {
            std::cerr << "Database connection is not available." << std::endl;
            return Json::Value(Json::arrayValue);
        }

        try 
        {
            std::cout << "DatabaseHandler::query sql:" << sql << std::endl;
            std::cout.flush();

            std::unique_ptr<sql::Statement> stmt(conn->createStatement());
            std::unique_ptr<sql::ResultSet> result(stmt->executeQuery(sql));
            return parse_result(result.get());
        } 
        catch (const sql::SQLException& e) 
        {
            std::cerr << "Database error: " << e.what() << std::endl;
            return Json::Value(Json::arrayValue);
        }
    }

    bool DatabaseHandler::execute(const std::string& sql)
    {
        if (!conn || conn->isClosed()) {
            std::cerr << "Database connection is not available." << std::endl;
            return false;
        }

        try {
            std::cout << "DatabaseHandler::execute sql:" << sql << std::endl;
            std::cout.flush();

            std::unique_ptr<sql::Statement> stmt(conn->createStatement());
            stmt->execute(sql);
            return true;
        } catch (const sql::SQLException& e) {
            std::cerr << "Database execute error: " << e.what() << std::endl;
            return false;
        }
    }

    bool DatabaseHandler::is_connected() const 
    {
        if (!conn || conn->isClosed()) {
            return false;
        }

        try {
            std::unique_ptr<sql::Statement> stmt(conn->createStatement());
            std::unique_ptr<sql::ResultSet> result(stmt->executeQuery("SELECT 1"));
            return result != nullptr && result->next();
        } catch (const sql::SQLException& e) {
            return false;
        }
    }

    void DatabaseHandler::reconnect() 
    {
        if (conn) 
        {
            try {
                conn->close();
            } catch (...) {
                // ignore
            }
        }
        
        connect(dbConfig);
    }

    void DatabaseHandler::connect(const DBConfig& config)
    {
        dbConfig = config;
        
        try 
        {
            std::cout << "DatabaseHandler::connect host:" << config.host << std::endl;
            std::cout << "DatabaseHandler::connect port:" << config.port << std::endl;
            std::cout << "DatabaseHandler::connect user:" << config.user << std::endl;
            std::cout << "DatabaseHandler::connect password:" << config.password << std::endl;
            std::cout.flush();

            // 使用JDBC API连接，传统MySQL协议
            std::stringstream ss;
            ss << "tcp://" << config.host << ":" << config.port;
            
            conn.reset(driver->connect(ss.str(), config.user, config.password));
            conn->setSchema(config.database);

            std::cout << "Database connection successful." << std::endl;
            std::cout.flush();
        } 
        catch (const sql::SQLException& e) 
        {
            std::cerr << "Database connection failed: " << e.what() << std::endl;
            conn.reset();
        }
    }

    Json::Value DatabaseHandler::parse_result(sql::ResultSet* result) 
    {
        Json::Value json_result(Json::arrayValue);
        
        if (!result) {
            return json_result;
        }

        sql::ResultSetMetaData* meta = result->getMetaData();
        int column_count = meta->getColumnCount();

        while (result->next()) 
        {
            Json::Value json_row;
            for(int index = 1; index <= column_count; ++index) 
            {
                std::string column_name = meta->getColumnName(index);
                int column_type = meta->getColumnType(index);

                switch(column_type) 
                {
                    case sql::DataType::VARCHAR:
                    case sql::DataType::CHAR:
                    case sql::DataType::LONGVARCHAR:
                    case sql::DataType::LONGVARBINARY:
                        json_row[column_name] = result->getString(index).c_str();
                        break;

                    case sql::DataType::INTEGER:
                    case sql::DataType::BIGINT:
                    case sql::DataType::MEDIUMINT:
                        json_row[column_name] = result->getInt64(index);
                        break;

                    case sql::DataType::SMALLINT:
                    case sql::DataType::TINYINT:
                        json_row[column_name] = result->getInt(index);
                        break;

                    case sql::DataType::DECIMAL:
                    case sql::DataType::NUMERIC:
                    case sql::DataType::DOUBLE:
                    case sql::DataType::REAL:
                        json_row[column_name] = static_cast<double>(result->getDouble(index));
                        break;

                    case sql::DataType::BIT:
                        json_row[column_name] = result->getBoolean(index);
                        break;

                    case sql::DataType::DATE:
                    case sql::DataType::TIMESTAMP:
                    case sql::DataType::TIME:
                    case sql::DataType::YEAR:
                        json_row[column_name] = result->getString(index).c_str();
                        break;

                    default:
                        json_row[column_name] = result->getString(index).c_str();
                }
            }

            json_result.append(json_row);
        }

        return json_result;
    }
}