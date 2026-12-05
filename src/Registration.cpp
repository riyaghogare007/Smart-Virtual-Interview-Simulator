#include "../include/Registration.h"
#include "../include/User.h"

#include <jdbc/mysql_driver.h>
#include <jdbc/mysql_connection.h>
#include <jdbc/cppconn/prepared_statement.h>
#include <jdbc/cppconn/resultset.h>

#include <windows.h>
#include <bcrypt.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_map>
#include <mutex>
#include <chrono>

// ==========================================
// FORWARD DECLARATIONS
// ==========================================

std::string generateSessionToken();
std::string createAdminSession(int adminId);

// ==========================================
// ENVIRONMENT VARIABLE
// ==========================================

const char* getEnvironmentVariable(const char* name)
{
    return std::getenv(name);
}

// ==========================================
// CONVERT BINARY DATA TO HEX
// ==========================================

std::string toHex(const std::vector<unsigned char>& data)
{
    std::ostringstream output;

    for (unsigned char value : data)
    {
        output << std::hex
               << std::setw(2)
               << std::setfill('0')
               << static_cast<int>(value);
    }

    return output.str();
}

// ==========================================
// CONVERT HEX TO BINARY
// ==========================================

bool fromHex(
    const std::string& hex,
    std::vector<unsigned char>& output
)
{
    if (hex.empty() || hex.size() % 2 != 0)
        return false;

    output.clear();

    for (size_t i = 0; i < hex.size(); i += 2)
    {
        unsigned int value = 0;

        std::istringstream input(hex.substr(i, 2));
        input >> std::hex >> value;

        if (input.fail() || value > 255)
            return false;

        output.push_back(static_cast<unsigned char>(value));
    }

    return true;
}

// ==========================================
// PASSWORD HASHING - PBKDF2 SHA256
// ==========================================

bool hashPassword(
    const std::string& password,
    std::string& hashedPassword
)
{
    BCRYPT_ALG_HANDLE algorithm = nullptr;

    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    );

    if (status != 0)
        return false;

    const ULONG iterations = 200000;

    std::vector<unsigned char> salt(16);
    std::vector<unsigned char> hash(32);

    status = BCryptGenRandom(
        nullptr,
        salt.data(),
        static_cast<ULONG>(salt.size()),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );

    if (status != 0)
    {
        BCryptCloseAlgorithmProvider(algorithm, 0);
        return false;
    }

    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        reinterpret_cast<PUCHAR>(
            const_cast<char*>(password.data())
        ),
        static_cast<ULONG>(password.size()),
        salt.data(),
        static_cast<ULONG>(salt.size()),
        iterations,
        hash.data(),
        static_cast<ULONG>(hash.size()),
        0
    );

    BCryptCloseAlgorithmProvider(algorithm, 0);

    if (status != 0)
        return false;

    hashedPassword =
        "pbkdf2_sha256$" +
        std::to_string(iterations) + "$" +
        toHex(salt) + "$" +
        toHex(hash);

    return true;
}

// ==========================================
// VERIFY PASSWORD
// ==========================================

bool verifyPassword(
    const std::string& password,
    const std::string& storedPasswordHash
)
{
    std::stringstream stream(storedPasswordHash);

    std::string algorithmName;
    std::string iterationsText;
    std::string saltHex;
    std::string hashHex;
    std::string extra;

    if (!std::getline(stream, algorithmName, '$') ||
        !std::getline(stream, iterationsText, '$') ||
        !std::getline(stream, saltHex, '$') ||
        !std::getline(stream, hashHex, '$') ||
        std::getline(stream, extra, '$'))
    {
        return false;
    }

    if (algorithmName != "pbkdf2_sha256" ||
        iterationsText != "200000")
    {
        return false;
    }

    std::vector<unsigned char> salt;
    std::vector<unsigned char> expectedHash;

    if (!fromHex(saltHex, salt) ||
        !fromHex(hashHex, expectedHash))
    {
        return false;
    }

    if (salt.size() != 16 || expectedHash.size() != 32)
        return false;

    BCRYPT_ALG_HANDLE algorithm = nullptr;

    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    );

    if (status != 0)
        return false;

    std::vector<unsigned char> calculatedHash(32);

    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        reinterpret_cast<PUCHAR>(
            const_cast<char*>(password.data())
        ),
        static_cast<ULONG>(password.size()),
        salt.data(),
        static_cast<ULONG>(salt.size()),
        200000,
        calculatedHash.data(),
        static_cast<ULONG>(calculatedHash.size()),
        0
    );

    BCryptCloseAlgorithmProvider(algorithm, 0);

    if (status != 0)
        return false;

    unsigned char difference = 0;

    for (size_t i = 0; i < expectedHash.size(); i++)
    {
        difference |= calculatedHash[i] ^ expectedHash[i];
    }

    return difference == 0;
}

// ==========================================
// JSON STRING ESCAPING
// ==========================================

std::string escapeJson(const std::string& value)
{
    std::string result;

    for (unsigned char c : value)
    {
        switch (c)
        {
        case '"':
            result += "\\\"";
            break;

        case '\\':
            result += "\\\\";
            break;

        case '\n':
            result += "\\n";
            break;

        case '\r':
            result += "\\r";
            break;

        case '\t':
            result += "\\t";
            break;

        default:
            if (c < 0x20)
            {
                result += ' ';
            }
            else
            {
                result += static_cast<char>(c);
            }
        }
    }

    return result;
}

// ==========================================
// JSON RESPONSE HELPER
// ==========================================

void sendJson(
    httplib::Response& res,
    int status,
    const std::string& message,
    bool success
)
{
    res.status = status;

    std::string json =
        std::string("{\"success\":") +
        (success ? "true" : "false") +
        ",\"message\":\"" + escapeJson(message) + "\"}";

    res.set_content(json, "application/json");
}

// ==========================================
// DATABASE CONNECTION HELPER
// ==========================================

std::unique_ptr<sql::Connection> connectToDatabase()
{
    const char* username =
        getEnvironmentVariable("MYSQL_USER");

    const char* dbPassword =
        getEnvironmentVariable("MYSQL_PASSWORD");

    if (username == nullptr || dbPassword == nullptr)
    {
        throw std::runtime_error(
            "Database configuration is missing."
        );
    }

    sql::mysql::MySQL_Driver* driver =
        sql::mysql::get_mysql_driver_instance();

    std::unique_ptr<sql::Connection> connection(
        driver->connect(
            "tcp://127.0.0.1:3306",
            username,
            dbPassword
        )
    );

    connection->setSchema("smart_interview_db");

    return connection;
}

// ==========================================
// SESSION CONFIGURATION
// ==========================================

const int SESSION_DURATION_MINUTES = 30;

// ==========================================
// CANDIDATE SESSION STRUCTURE
// ==========================================

struct CandidateSession
{
    int candidateId;
    std::chrono::steady_clock::time_point expiresAt;
};

std::unordered_map<std::string, CandidateSession> sessions;
std::mutex sessionsMutex;

// ==========================================
// ADMIN SESSION STRUCTURE
// ==========================================

struct AdminSession
{
    int adminId;
    std::chrono::steady_clock::time_point expiresAt;
};

std::unordered_map<std::string, AdminSession> adminSessions;
std::mutex adminSessionsMutex;

// ==========================================
// GENERATE SECURE RANDOM SESSION TOKEN
// ==========================================

std::string generateSessionToken()
{
    std::vector<unsigned char> randomBytes(32);

    NTSTATUS status = BCryptGenRandom(
        nullptr,
        randomBytes.data(),
        static_cast<ULONG>(randomBytes.size()),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );

    if (status != 0)
    {
        throw std::runtime_error(
            "Could not generate session token."
        );
    }

    return toHex(randomBytes);
}

// ==========================================
// READ COOKIE VALUE
// ==========================================

std::string readCookie(
    const httplib::Request& req,
    const std::string& cookieName
)
{
    if (!req.has_header("Cookie"))
        return "";

    std::string cookies = req.get_header_value("Cookie");

    const std::string key = cookieName + "=";

    size_t start = 0;

    while (start < cookies.length())
    {
        // Skip semicolons, spaces and tabs.
        while (start < cookies.length() &&
              (cookies[start] == ';' ||
               cookies[start] == ' ' ||
               cookies[start] == '\t'))
        {
            start++;
        }

        size_t end = cookies.find(';', start);

        if (end == std::string::npos)
            end = cookies.length();

        std::string cookie = cookies.substr(
            start,
            end - start
        );

        if (cookie.compare(0, key.length(), key) == 0)
        {
            std::string token = cookie.substr(key.length());

            if (token.size() != 64)
                return "";

            for (unsigned char c : token)
            {
                if (!std::isxdigit(c))
                    return "";
            }

            return token;
        }

        start = end + 1;
    }

    return "";
}

// ==========================================
// READ CANDIDATE SESSION COOKIE
// ==========================================

std::string getSessionToken(const httplib::Request& req)
{
    return readCookie(req, "candidate_session");
}

// ==========================================
// READ ADMIN SESSION COOKIE
// ==========================================

std::string getAdminSessionToken(const httplib::Request& req)
{
    return readCookie(req, "admin_session");
}

// ==========================================
// CREATE CANDIDATE SESSION
// ==========================================

std::string createCandidateSession(int candidateId)
{
    std::string token = generateSessionToken();

    CandidateSession session;

    session.candidateId = candidateId;

    session.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    std::lock_guard<std::mutex> lock(sessionsMutex);

    sessions[token] = session;

    return token;
}

// ==========================================
// VALIDATE CANDIDATE SESSION
// ==========================================

bool isCandidateAuthenticated(const httplib::Request& req)
{
    std::string token = getSessionToken(req);

    if (token.empty())
        return false;

    std::lock_guard<std::mutex> lock(sessionsMutex);

    auto it = sessions.find(token);

    if (it == sessions.end())
        return false;

    if (std::chrono::steady_clock::now() >= it->second.expiresAt)
    {
        sessions.erase(it);
        return false;
    }

    // Refresh session expiry after activity.
    it->second.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    return true;
}

// ==========================================
// GET AUTHENTICATED CANDIDATE ID
// ==========================================

int getAuthenticatedCandidateId(const httplib::Request& req)
{
    std::string token = getSessionToken(req);

    if (token.empty())
        return -1;

    std::lock_guard<std::mutex> lock(sessionsMutex);

    auto it = sessions.find(token);

    if (it == sessions.end())
        return -1;

    if (std::chrono::steady_clock::now() >= it->second.expiresAt)
    {
        sessions.erase(it);
        return -1;
    }

    it->second.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    return it->second.candidateId;
}

// ==========================================
// CANDIDATE LOGOUT
// ==========================================

void logoutCandidate(
    const httplib::Request& req,
    httplib::Response& res
)
{
    std::string token = getSessionToken(req);

    if (!token.empty())
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        sessions.erase(token);
    }

    res.set_header(
        "Set-Cookie",
        "candidate_session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0"
    );

    sendJson(
        res,
        200,
        "Logged out successfully.",
        true
    );
}

// ==========================================
// CREATE ADMIN SESSION
// ==========================================

std::string createAdminSession(int adminId)
{
    std::string token = generateSessionToken();

    AdminSession session;

    session.adminId = adminId;

    session.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    std::lock_guard<std::mutex> lock(adminSessionsMutex);

    adminSessions[token] = session;

    return token;
}

// ==========================================
// VALIDATE ADMIN SESSION
// ==========================================

bool isAdminAuthenticated(const httplib::Request& req)
{
    std::string token = getAdminSessionToken(req);

    if (token.empty())
        return false;

    std::lock_guard<std::mutex> lock(adminSessionsMutex);

    auto it = adminSessions.find(token);

    if (it == adminSessions.end())
        return false;

    if (std::chrono::steady_clock::now() >= it->second.expiresAt)
    {
        adminSessions.erase(it);
        return false;
    }

    // Refresh session expiry after activity.
    it->second.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    return true;
}

// ==========================================
// GET AUTHENTICATED ADMIN ID
// ==========================================

int getAuthenticatedAdminId(const httplib::Request& req)
{
    std::string token = getAdminSessionToken(req);

    if (token.empty())
        return -1;

    std::lock_guard<std::mutex> lock(adminSessionsMutex);

    auto it = adminSessions.find(token);

    if (it == adminSessions.end())
        return -1;

    if (std::chrono::steady_clock::now() >= it->second.expiresAt)
    {
        adminSessions.erase(it);
        return -1;
    }

    it->second.expiresAt =
        std::chrono::steady_clock::now() +
        std::chrono::minutes(SESSION_DURATION_MINUTES);

    return it->second.adminId;
}

// ==========================================
// CANDIDATE REGISTRATION
// ==========================================

void registerCandidate(
    const httplib::Request& req,
    httplib::Response& res
)
{
    try
    {
        if (!req.has_param("fullName") ||
            !req.has_param("email") ||
            !req.has_param("phone") ||
            !req.has_param("password"))
        {
            sendJson(res, 400, "All fields are required.", false);
            return;
        }

        std::string fullName = req.get_param_value("fullName");
        std::string email = req.get_param_value("email");
        std::string phone = req.get_param_value("phone");
        std::string password = req.get_param_value("password");

        if (fullName.size() < 2 || fullName.size() > 100)
        {
            sendJson(res, 400,
                "Name must contain 2 to 100 characters.", false);
            return;
        }

        if (email.empty() || email.size() > 150 ||
            email.find('@') == std::string::npos)
        {
            sendJson(res, 400,
                "Please enter a valid email address.", false);
            return;
        }

        if (phone.size() < 7 || phone.size() > 15)
        {
            sendJson(res, 400,
                "Please enter a valid phone number.", false);
            return;
        }

        if (password.size() < 8 || password.size() > 128)
        {
            sendJson(res, 400,
                "Password must contain 8 to 128 characters.", false);
            return;
        }

        std::string passwordHash;

        if (!hashPassword(password, passwordHash))
        {
            sendJson(res, 500,
                "Password processing failed.", false);
            return;
        }

        User candidate(fullName, email, phone, passwordHash);

        std::unique_ptr<sql::Connection> connection =
            connectToDatabase();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "INSERT INTO candidates "
                "(full_name, email, phone, password_hash) "
                "VALUES (?, ?, ?, ?)"
            )
        );

        statement->setString(1, candidate.getFullName());
        statement->setString(2, candidate.getEmail());
        statement->setString(3, candidate.getPhone());
        statement->setString(4, candidate.getPasswordHash());

        statement->executeUpdate();

        std::cout << "Candidate registered successfully.\n";

        sendJson(res, 201,
            "Candidate registered successfully.", true);
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "Registration database error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "Registration could not be completed.", false);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Registration error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "An internal server error occurred.", false);
    }
}

// ==========================================
// CANDIDATE LOGIN
// ==========================================

void loginCandidate(
    const httplib::Request& req,
    httplib::Response& res
)
{
    try
    {
        if (!req.has_param("email") ||
            !req.has_param("password"))
        {
            sendJson(res, 400,
                "Email and password are required.", false);
            return;
        }

        std::string email = req.get_param_value("email");
        std::string password = req.get_param_value("password");

        if (email.empty() || email.size() > 150 ||
            password.empty() || password.size() > 128)
        {
            sendJson(res, 400,
                "Invalid login details.", false);
            return;
        }

        std::unique_ptr<sql::Connection> connection =
            connectToDatabase();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "SELECT candidate_id, password_hash, status "
                "FROM candidates WHERE email = ?"
            )
        );

        statement->setString(1, email);

        std::unique_ptr<sql::ResultSet> result(
            statement->executeQuery()
        );

        if (!result->next())
        {
            sendJson(res, 401,
                "Invalid email or password.", false);
            return;
        }

        std::string storedPasswordHash =
            result->getString("password_hash");

        if (!verifyPassword(password, storedPasswordHash))
        {
            sendJson(res, 401,
                "Invalid email or password.", false);
            return;
        }

        // Check candidate account status.
        std::string candidateStatus =
            result->getString("status");

        if (candidateStatus != "Active")
        {
            sendJson(res, 403,
                "Your account is inactive. Please contact the administrator.",
                false);
            return;
        }

        int candidateId = result->getInt("candidate_id");

        std::string sessionToken =
            createCandidateSession(candidateId);

        res.set_header(
            "Set-Cookie",
            "candidate_session=" + sessionToken +
            "; HttpOnly; SameSite=Strict; Path=/; Max-Age=1800"
        );

        std::cout << "Candidate login successful.\n";

        sendJson(res, 200, "Login successful!", true);
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "Login database error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "Login could not be completed.", false);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Login error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "An internal server error occurred.", false);
    }
}

// ==========================================
// ADMIN REGISTRATION
// ==========================================

void registerAdmin(
    const httplib::Request& req,
    httplib::Response& res
)
{
    try
    {
        if (!req.has_param("name") ||
            !req.has_param("email") ||
            !req.has_param("password") ||
            !req.has_param("setupToken"))
        {
            sendJson(res, 400,
                "All fields are required.", false);
            return;
        }

        std::string name = req.get_param_value("name");
        std::string email = req.get_param_value("email");
        std::string password = req.get_param_value("password");
        std::string setupToken = req.get_param_value("setupToken");

        if (name.size() < 2 || name.size() > 100)
        {
            sendJson(res, 400,
                "Name must contain 2 to 100 characters.", false);
            return;
        }

        if (email.empty() || email.size() > 150 ||
            email.find('@') == std::string::npos)
        {
            sendJson(res, 400,
                "Please enter a valid email address.", false);
            return;
        }

        if (password.size() < 8 || password.size() > 128)
        {
            sendJson(res, 400,
                "Password must contain 8 to 128 characters.", false);
            return;
        }

        const char* configuredToken =
            getEnvironmentVariable("ADMIN_SETUP_TOKEN");

        if (configuredToken == nullptr ||
            setupToken.empty() ||
            setupToken != configuredToken)
        {
            sendJson(res, 403,
                "Admin setup authorization failed.", false);
            return;
        }

        std::unique_ptr<sql::Connection> connection =
            connectToDatabase();

        std::unique_ptr<sql::PreparedStatement> countStatement(
            connection->prepareStatement(
                "SELECT COUNT(*) AS total FROM admins"
            )
        );

        std::unique_ptr<sql::ResultSet> countResult(
            countStatement->executeQuery()
        );

        if (!countResult->next() ||
            countResult->getInt("total") != 0)
        {
            sendJson(res, 403,
                "Admin registration is already closed.", false);
            return;
        }

        std::string passwordHash;

        if (!hashPassword(password, passwordHash))
        {
            sendJson(res, 500,
                "Password processing failed.", false);
            return;
        }

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "INSERT INTO admins (name, email, password_hash) "
                "VALUES (?, ?, ?)"
            )
        );

        statement->setString(1, name);
        statement->setString(2, email);
        statement->setString(3, passwordHash);

        statement->executeUpdate();

        std::cout << "Admin registered successfully.\n";

        sendJson(res, 201,
            "Admin registered successfully.", true);
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "Admin registration database error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "Admin registration could not be completed.", false);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Admin registration error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "An internal server error occurred.", false);
    }
}

// ==========================================
// ADMIN LOGIN
// ==========================================

void loginAdmin(
    const httplib::Request& req,
    httplib::Response& res
)
{
    try
    {
        if (!req.has_param("email") ||
            !req.has_param("password"))
        {
            sendJson(res, 400,
                "Email and password are required.", false);
            return;
        }

        std::string email = req.get_param_value("email");
        std::string password = req.get_param_value("password");

        if (email.empty() || email.size() > 150 ||
            password.empty() || password.size() > 128)
        {
            sendJson(res, 400,
                "Invalid login details.", false);
            return;
        }

        std::unique_ptr<sql::Connection> connection =
            connectToDatabase();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "SELECT admin_id, password_hash "
                "FROM admins WHERE email = ?"
            )
        );

        statement->setString(1, email);

        std::unique_ptr<sql::ResultSet> result(
            statement->executeQuery()
        );

        if (!result->next())
        {
            sendJson(res, 401,
                "Invalid email or password.", false);
            return;
        }

        std::string storedPasswordHash =
            result->getString("password_hash");

        if (!verifyPassword(password, storedPasswordHash))
        {
            sendJson(res, 401,
                "Invalid email or password.", false);
            return;
        }

        int adminId = result->getInt("admin_id");

        std::string sessionToken =
            createAdminSession(adminId);

        res.set_header(
            "Set-Cookie",
            "admin_session=" + sessionToken +
            "; HttpOnly; SameSite=Strict; Path=/; Max-Age=1800"
        );

        std::cout << "Admin login successful.\n";

        sendJson(res, 200,
            "Admin login successful.", true);
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "Admin login database error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "Admin login could not be completed.", false);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Admin login error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "An internal server error occurred.", false);
    }
}

// ==========================================
// CONSTANT-TIME TOKEN COMPARISON
// ==========================================

bool constantTimeTokenEquals(
    const std::string& first,
    const std::string& second
)
{
    if (first.size() != second.size())
        return false;

    unsigned char difference = 0;

    for (size_t i = 0; i < first.size(); i++)
    {
        difference |=
            static_cast<unsigned char>(first[i]) ^
            static_cast<unsigned char>(second[i]);
    }

    return difference == 0;
}

// ==========================================
// ADMIN PASSWORD RESET - ONE TIME
// ==========================================

void resetAdminPassword(
    const httplib::Request& req,
    httplib::Response& res
)
{
    try
    {
        if (req.body.size() > 4096)
        {
            sendJson(res, 413,
                "Request is too large.", false);
            return;
        }

        if (!req.has_param("email") ||
            !req.has_param("newPassword") ||
            !req.has_param("resetToken"))
        {
            sendJson(res, 400,
                "All fields are required.", false);
            return;
        }

        std::string email = req.get_param_value("email");
        std::string newPassword = req.get_param_value("newPassword");
        std::string resetToken = req.get_param_value("resetToken");

        if (email.empty() || email.size() > 150 ||
            email.find('@') == std::string::npos)
        {
            sendJson(res, 400,
                "Invalid email address.", false);
            return;
        }

        if (newPassword.size() < 8 ||
            newPassword.size() > 128)
        {
            sendJson(res, 400,
                "Password must contain 8 to 128 characters.", false);
            return;
        }

        const char* configuredToken =
            getEnvironmentVariable("ADMIN_PASSWORD_RESET_TOKEN");

        if (configuredToken == nullptr ||
            std::string(configuredToken).size() != 64 ||
            resetToken.size() != 64 ||
            !constantTimeTokenEquals(resetToken, configuredToken))
        {
            sendJson(res, 403,
                "Password reset authorization failed.", false);
            return;
        }

        std::string passwordHash;

        if (!hashPassword(newPassword, passwordHash))
        {
            sendJson(res, 500,
                "Password processing failed.", false);
            return;
        }

        std::unique_ptr<sql::Connection> connection =
            connectToDatabase();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "UPDATE admins "
                "SET password_hash = ? "
                "WHERE email = ?"
            )
        );

        statement->setString(1, passwordHash);
        statement->setString(2, email);

        int affectedRows = statement->executeUpdate();

        if (affectedRows != 1)
        {
            sendJson(res, 404,
                "Admin account was not found.", false);
            return;
        }

        // Invalidate all active admin sessions.
        {
            std::lock_guard<std::mutex> lock(adminSessionsMutex);
            adminSessions.clear();
        }

        // Disable reset token for this server process.
        _putenv_s("ADMIN_PASSWORD_RESET_TOKEN", "");

        std::cout << "Admin password reset successfully.\n";

        sendJson(res, 200,
            "Admin password reset successfully. Please log in again.",
            true);
    }
    catch (const sql::SQLException& error)
    {
        std::cerr << "Admin password reset database error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "Password reset could not be completed.", false);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Admin password reset error: "
                  << error.what() << '\n';

        sendJson(res, 500,
            "An internal server error occurred.", false);
    }
}

// ==========================================
// ADMIN LOGOUT
// ==========================================

void logoutAdmin(
    const httplib::Request& req,
    httplib::Response& res
)
{
    std::string token = getAdminSessionToken(req);

    if (!token.empty())
    {
        std::lock_guard<std::mutex> lock(adminSessionsMutex);
        adminSessions.erase(token);
    }

    res.set_header(
        "Set-Cookie",
        "admin_session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0"
    );

    sendJson(res, 200,
        "Admin logged out successfully.", true);
}