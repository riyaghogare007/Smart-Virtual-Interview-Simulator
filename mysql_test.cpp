
#include <jdbc/mysql_driver.h>
#include <jdbc/mysql_connection.h>

#include <cstdlib>
#include <iostream>
#include <memory>

int main()
{
    try
    {
        const char* username = std::getenv("MYSQL_USER");
        const char* password = std::getenv("MYSQL_PASSWORD");

        if (username == nullptr || password == nullptr)
        {
            std::cerr << "MYSQL_USER or MYSQL_PASSWORD environment variable is missing.\n";
            return 1;
        }

        sql::mysql::MySQL_Driver* driver =
            sql::mysql::get_mysql_driver_instance();

        std::unique_ptr<sql::Connection> connection(
            driver->connect(
                "tcp://127.0.0.1:3306",
                username,
                password
            )
        );

        connection->setSchema("smart_interview_db");

        std::cout << "Successfully connected to MySQL!\n";
        std::cout << "Database: smart_interview_db\n";
        std::cout << "User: " << username << '\n';
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "MySQL error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
