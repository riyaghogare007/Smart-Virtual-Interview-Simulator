
#include "httplib.h"
#include "include/Registration.h"
#include "include/GeminiService.h"
#include "include/Interview.h"
#include "include/TheoryQuestion.h"
#include "include/MCQQuestion.h"

#include <nlohmann/json.hpp>

#include <jdbc/mysql_driver.h>
#include <jdbc/mysql_connection.h>
#include <jdbc/cppconn/prepared_statement.h>
#include <jdbc/cppconn/resultset.h>
#include <jdbc/cppconn/statement.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <exception>
#include <memory>
#include <set>
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>

#ifdef _MSC_VER
#pragma comment(lib, "winhttp.lib")
#endif

using json = nlohmann::json;

// ======================================
// DATABASE CONNECTION
// ======================================

std::unique_ptr<sql::Connection> connectTechnicalDatabase()
{
    const char* username = std::getenv("MYSQL_USER");
    const char* password = std::getenv("MYSQL_PASSWORD");

    if (username == nullptr || password == nullptr)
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
            password
        )
    );

    connection->setSchema("smart_interview_db");

    return connection;
}

// ======================================
// VALIDATE TECHNICAL SUBJECT
// ======================================

bool isValidTechnicalSubject(const std::string& subject)
{
    const std::vector<std::string> subjects = {
        "C Programming",
        "C++ Programming",
        "OOP Concepts",
        "DBMS and SQL",
        "Operating Systems",
        "Computer Networks",
        "Java Programming",
        "Python Programming"
    };

    return std::find(
        subjects.begin(),
        subjects.end(),
        subject
    ) != subjects.end();
}

// ======================================
// JSON RESPONSE HELPERS
// ======================================

void sendApiError(
    httplib::Response& res,
    int status,
    const std::string& message
)
{
    res.status = status;

    json output;
    output["success"] = false;
    output["message"] = message;

    res.set_content(
        output.dump(),
        "application/json; charset=UTF-8"
    );
}

void sendApiSuccess(
    httplib::Response& res,
    const json& output
)
{
    res.status = 200;

    res.set_content(
        output.dump(),
        "application/json; charset=UTF-8"
    );
}

// ======================================
// ONLINE COMPILER HTTP HELPER
// ======================================

struct WinHttpHandle
{
    HINTERNET handle = nullptr;

    explicit WinHttpHandle(HINTERNET value)
        : handle(value)
    {
    }

    ~WinHttpHandle()
    {
        if (handle)
        {
            WinHttpCloseHandle(handle);
        }
    }

    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    operator HINTERNET() const
    {
        return handle;
    }
};

json callOnlineCompiler(const json& payload)
{
    const char* apiKey =
        std::getenv("ONLINECOMPILER_API_KEY");

    if (apiKey == nullptr || std::string(apiKey).empty())
    {
        throw std::runtime_error(
            "OnlineCompiler API key is not configured."
        );
    }

    std::string key(apiKey);

    if (key.find('\r') != std::string::npos ||
        key.find('\n') != std::string::npos)
    {
        throw std::runtime_error(
            "Invalid OnlineCompiler API key configuration."
        );
    }

    WinHttpHandle session(
        WinHttpOpen(
            L"SmartVirtualInterviewSimulator/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        )
    );

    if (!session.handle)
    {
        throw std::runtime_error(
            "Could not initialize HTTPS connection."
        );
    }

    WinHttpHandle connection(
        WinHttpConnect(
            session,
            L"api.onlinecompiler.io",
            INTERNET_DEFAULT_HTTPS_PORT,
            0
        )
    );

    if (!connection.handle)
    {
        throw std::runtime_error(
            "Could not connect to OnlineCompiler."
        );
    }

    WinHttpHandle request(
        WinHttpOpenRequest(
            connection,
            L"POST",
            L"/api/run-code-sync/",
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        )
    );

    if (!request.handle)
    {
        throw std::runtime_error(
            "Could not create compiler request."
        );
    }

    WinHttpSetTimeouts(
        request,
        5000,
        5000,
        10000,
        35000
    );

    // Prepare authentication headers.
    std::wstring headers = L"Authorization: ";

    for (unsigned char character : key)
    {
        headers.push_back(
            static_cast<wchar_t>(character)
        );
    }

    headers +=
        L"\r\nContent-Type: application/json\r\n";

    if (!WinHttpAddRequestHeaders(
        request,
        headers.c_str(),
        static_cast<DWORD>(headers.length()),
        WINHTTP_ADDREQ_FLAG_ADD |
        WINHTTP_ADDREQ_FLAG_REPLACE
    ))
    {
        throw std::runtime_error(
            "Could not configure compiler request headers."
        );
    }

    // Convert JSON request to UTF-8.
    std::string requestBody = payload.dump();

    BOOL sent = WinHttpSendRequest(
        request,
        WINHTTP_NO_ADDITIONAL_HEADERS,
        0,
        const_cast<char*>(requestBody.data()),
        static_cast<DWORD>(requestBody.size()),
        static_cast<DWORD>(requestBody.size()),
        0
    );

    if (!sent)
    {
        throw std::runtime_error(
            "Could not send code to OnlineCompiler."
        );
    }

    if (!WinHttpReceiveResponse(request, nullptr))
    {
        throw std::runtime_error(
            "Could not receive compiler response."
        );
    }

    // Read HTTP status.
    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);

    if (!WinHttpQueryHeaders(
        request,
        WINHTTP_QUERY_STATUS_CODE |
        WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        &statusCode,
        &statusSize,
        WINHTTP_NO_HEADER_INDEX
    ))
    {
        throw std::runtime_error(
            "Could not read compiler response status."
        );
    }

    // Read response body.
    std::string responseBody;

    while (true)
    {
        DWORD available = 0;

        if (!WinHttpQueryDataAvailable(
            request,
            &available
        ))
        {
            throw std::runtime_error(
                "Could not read compiler response data."
            );
        }

        if (available == 0)
        {
            break;
        }

        if (responseBody.size() + available > 262144)
        {
            throw std::runtime_error(
                "Compiler response is too large."
            );
        }

        std::vector<char> buffer(available);

        DWORD downloaded = 0;

        if (!WinHttpReadData(
            request,
            buffer.data(),
            available,
            &downloaded
        ))
        {
            throw std::runtime_error(
                "Could not download compiler response."
            );
        }

        responseBody.append(
            buffer.data(),
            downloaded
        );
    }

    json result;

    try
    {
        result = json::parse(responseBody);
    }
    catch (...)
    {
        throw std::runtime_error(
            "OnlineCompiler returned an invalid response."
        );
    }

    if (statusCode < 200 || statusCode >= 300)
    {
        std::string message =
            result.value(
                "error",
                std::string("OnlineCompiler request failed.")
            );

        throw std::runtime_error(
            "OnlineCompiler HTTP " +
            std::to_string(statusCode) +
            ": " + message
        );
    }

    return result;
}

// ======================================
// MAIN FUNCTION
// ======================================

int main()
{
   
    httplib::Server server;

    // ======================================
    // CANDIDATE APIs
    // ======================================

    server.Post("/api/register", registerCandidate);
    server.Post("/api/login", loginCandidate);
    server.Post("/api/logout", logoutCandidate);

// ======================================
// CODING ROUND - RUN CODE API
// ======================================

server.Post(
    "/api/run-code",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Candidate authentication
            if (!isCandidateAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in to run code."
                );
                return;
            }

            // Validate request size
            if (req.body.size() > 20000)
            {
                sendApiError(
                    res,
                    413,
                    "Submitted code is too large."
                );
                return;
            }

            json input = json::parse(req.body);

            if (!input.contains("language") ||
                !input.contains("source_code") ||
                !input["language"].is_string() ||
                !input["source_code"].is_string())
            {
                sendApiError(
                    res,
                    400,
                    "Language and source code are required."
                );
                return;
            }

            std::string language =
                input["language"].get<std::string>();

            std::string sourceCode =
                input["source_code"].get<std::string>();
                std::string programInput = "";

if (input.contains("input") && !input["input"].is_null())
{
    if (!input["input"].is_string())
    {
        sendApiError(res, 400, "Invalid program input.");
        return;
    }

    programInput = input["input"].get<std::string>();

    if (programInput.size() > 20000)
    {
        sendApiError(res, 400, "Program input is too large.");
        return;
    }
}

            if (sourceCode.empty())
            {
                sendApiError(
                    res,
                    400,
                    "Please write some code first."
                );
                return;
            }

            if (sourceCode.size() > 15000)
            {
                sendApiError(
                    res,
                    400,
                    "Source code exceeds the allowed limit."
                );
                return;
            }

            // Map frontend language to compiler ID
            std::string compiler;

            if (language == "cpp")
            {
                compiler = "g++-15";
            }
            else if (language == "java")
            {
                compiler = "openjdk-25";
            }
            else if (language == "python")
            {
                compiler = "python-3.14";
            }
            else
            {
                sendApiError(
                    res,
                    400,
                    "Unsupported programming language."
                );
                return;
            }

            // Build compiler request
            json payload;

            payload["compiler"] = compiler;
            payload["code"] = sourceCode;
            payload["input"] = programInput;

            // Send code to OnlineCompiler
            json result = callOnlineCompiler(payload);

            // Return execution result
            json output;

            output["success"] = true;
            output["result"] = result;

            sendApiSuccess(res, output);
        }
        catch (const json::exception&)
        {
            sendApiError(
                res,
                400,
                "Invalid JSON request."
            );
        }
        catch (const std::exception& error)
        {
            std::cerr
                << "Code execution error: "
                << error.what()
                << std::endl;

            sendApiError(
                res,
                502,
                "Code execution service is unavailable. Please try again."
            );
        }
    }
);

    // ======================================
    // ADMIN APIs
    // ======================================

   // Admin routes
server.Post("/api/admin/register", registerAdmin);  // Line 573
server.Post("/api/admin/login", loginAdmin);        // Line 574
server.Post("/api/admin/logout", logoutAdmin);      // Line 575

server.Post("/api/admin/reset-password", resetAdminPassword); // Line 576
    // ======================================
    // ADMIN SESSION
    // ======================================

    server.Get(
        "/api/admin/session",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            json output;
            output["success"] = true;
            output["message"] = "Admin session is active.";

            sendApiSuccess(res, output);
        }
    );

    // ======================================
    // CANDIDATE SESSION
    // ======================================

    server.Get(
        "/api/session",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isCandidateAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in."
                );
                return;
            }

            json output;
            output["success"] = true;
            output["message"] = "Session is active.";

            sendApiSuccess(res, output);
        }
    );

    // ======================================
    // HR BATCH FEEDBACK API
    // ======================================

    server.Post(
        "/api/hr-feedback-batch",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in before requesting feedback."
                    );
                    return;
                }

                json body = json::parse(req.body);

                if (!body.contains("answers") ||
                    !body["answers"].is_array())
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid answers format."
                    );
                    return;
                }

                std::vector<InterviewAnswer> answers;

                for (const auto& item : body["answers"])
                {
                    if (!item.is_object() ||
                        !item.contains("question") ||
                        !item.contains("answer") ||
                        !item["question"].is_string() ||
                        !item["answer"].is_string())
                    {
                        sendApiError(
                            res,
                            400,
                            "Each answer must contain a question and answer."
                        );
                        return;
                    }

                    std::string question =
                        item["question"].get<std::string>();

                    std::string answer =
                        item["answer"].get<std::string>();

                    if (question.empty() || answer.empty())
                    {
                        sendApiError(
                            res,
                            400,
                            "Question and answer cannot be empty."
                        );
                        return;
                    }

                    answers.push_back({
                        question,
                        answer
                    });
                }

                if (answers.empty() || answers.size() > 5)
                {
                    sendApiError(
                        res,
                        400,
                        "Submit between one and five answers."
                    );
                    return;
                }

                std::vector<std::string> feedback =
                    generateGeminiBatchFeedback(answers);

                if (feedback.size() != answers.size())
                {
                    throw std::runtime_error(
                        "Gemini returned an unexpected feedback count."
                    );
                }

                json output;
                output["success"] = true;
                output["feedback"] = feedback;

                sendApiSuccess(res, output);
            }
            catch (const json::exception&)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid JSON request."
                );
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "HR feedback error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to generate HR feedback."
                );
            }
        }
    );

    // ======================================
    // GET MCQ SUBJECTS API
    // ======================================

    server.Get(
        "/api/mcq-subjects",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isCandidateAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in."
                );
                return;
            }

            json output;

            output["success"] = true;
            output["subjects"] = {
                "C Programming",
                "C++ Programming",
                "OOP Concepts",
                "DBMS and SQL",
                "Operating Systems",
                "Computer Networks",
                "Java Programming",
                "Python Programming",
                "Mixed Questions"
            };

            sendApiSuccess(res, output);
        }
    );

    // ======================================
    // GET MCQ QUESTIONS API
    // ======================================

    server.Get(
        "/api/mcq-questions",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                // Check candidate authentication
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in before starting an MCQ test."
                    );
                    return;
                }

                // Check subject parameter
                if (!req.has_param("subject"))
                {
                    sendApiError(
                        res,
                        400,
                        "MCQ subject is required."
                    );
                    return;
                }

                const std::string subject =
                    req.get_param_value("subject");

                const bool isMixed =
                    (subject == "Mixed Questions");

                if (!isMixed && !isValidTechnicalSubject(subject))
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid MCQ subject."
                    );
                    return;
                }

                // Connect to database
                auto connection = connectTechnicalDatabase();

                // Select 10 random questions
                std::string query;

                if (isMixed)
                {
                    query =
                        "SELECT question_id, question_text, "
                        "option_a, option_b, option_c, option_d, "
                        "correct_option "
                        "FROM mcq_questions "
                        "ORDER BY RAND() LIMIT 10";
                }
                else
                {
                    query =
                        "SELECT question_id, question_text, "
                        "option_a, option_b, option_c, option_d, "
                        "correct_option "
                        "FROM mcq_questions "
                        "WHERE subject = ? "
                        "ORDER BY RAND() LIMIT 10";
                }

                std::unique_ptr<sql::PreparedStatement> questionStatement(
                    connection->prepareStatement(query)
                );

                if (!isMixed)
                {
                    questionStatement->setString(1, subject);
                }

                std::unique_ptr<sql::ResultSet> result(
                    questionStatement->executeQuery()
                );

                // Load questions using MCQQuestion class
                std::vector<MCQQuestion> mcqQuestions;

                while (result->next())
                {
                    int questionId =
                        result->getInt("question_id");

                    std::string questionText =
                        result->getString("question_text");

                    std::string optionA =
                        result->getString("option_a");

                    std::string optionB =
                        result->getString("option_b");

                    std::string optionC =
                        result->getString("option_c");

                    std::string optionD =
                        result->getString("option_d");

                    std::string correctOption =
                        result->getString("correct_option");

                    mcqQuestions.emplace_back(
                        questionId,
                        questionText,
                        optionA,
                        optionB,
                        optionC,
                        optionD,
                        correctOption
                    );
                }

                // Ensure exactly 10 questions are available
                if (mcqQuestions.size() != 10)
                {
                    sendApiError(
                        res,
                        404,
                        "Ten questions are not available for this selection."
                    );
                    return;
                }

                // Start database transaction
                connection->setAutoCommit(false);

                int attemptId = 0;

                try
                {
                    // Create MCQ attempt
                    std::unique_ptr<sql::PreparedStatement> attemptStatement(
                        connection->prepareStatement(
                            "INSERT INTO mcq_attempts "
                            "(candidate_id, subject, total_questions) "
                            "VALUES (?, ?, ?)"
                        )
                    );

                    attemptStatement->setInt(
                        1,
                        getAuthenticatedCandidateId(req)
                    );

                    attemptStatement->setString(2, subject);
                    attemptStatement->setInt(3, 10);

                    attemptStatement->executeUpdate();

                    // Retrieve generated attempt ID
                    std::unique_ptr<sql::Statement> idStatement(
                        connection->createStatement()
                    );

                    std::unique_ptr<sql::ResultSet> idResult(
                        idStatement->executeQuery(
                            "SELECT LAST_INSERT_ID() AS attempt_id"
                        )
                    );

                    if (idResult->next())
                    {
                        attemptId =
                            idResult->getInt("attempt_id");
                    }

                    if (attemptId <= 0)
                    {
                        throw std::runtime_error(
                            "Could not create MCQ attempt."
                        );
                    }

                    // Store selected question IDs
                    std::unique_ptr<sql::PreparedStatement> mappingStatement(
                        connection->prepareStatement(
                            "INSERT INTO mcq_attempt_questions "
                            "(attempt_id, question_id) "
                            "VALUES (?, ?)"
                        )
                    );

                    for (const auto& question : mcqQuestions)
                    {
                        mappingStatement->setInt(1, attemptId);

                        mappingStatement->setInt(
                            2,
                            question.getQuestionId()
                        );

                        mappingStatement->executeUpdate();
                    }

                    connection->commit();
                    connection->setAutoCommit(true);
                }
                catch (...)
                {
                    connection->rollback();
                    connection->setAutoCommit(true);
                    throw;
                }

                // Prepare response without correct answers
                json questions = json::array();

                for (const auto& question : mcqQuestions)
                {
                    json item;

                    item["question_id"] =
                        question.getQuestionId();

                    item["question_text"] =
                        question.getQuestionText();

                    item["option_a"] =
                        question.getOptionA();

                    item["option_b"] =
                        question.getOptionB();

                    item["option_c"] =
                        question.getOptionC();

                    item["option_d"] =
                        question.getOptionD();

                    questions.push_back(item);
                }

                json output;

                output["success"] = true;
                output["message"] =
                    "MCQ questions loaded successfully.";

                output["attempt_id"] = attemptId;
                output["subject"] = subject;
                output["total_questions"] = mcqQuestions.size();
                output["questions"] = questions;

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "MCQ questions error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to load MCQ questions."
                );
            }
        }
    );


    // ======================================
    // POST MCQ SUBMISSION API
    // ======================================

    server.Post(
        "/api/mcq-submit",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                // 1. Check candidate authentication
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please login first."
                    );
                    return;
                }

                // Use the existing candidate ID function
                int candidateId = getAuthenticatedCandidateId(req);

                if (candidateId <= 0)
                {
                    sendApiError(
                        res,
                        401,
                        "Invalid session. Please login again."
                    );
                    return;
                }

                // 2. Parse submission JSON
                json input = json::parse(req.body);

                if (!input.contains("attempt_id") ||
                    !input.contains("answers") ||
                    !input["attempt_id"].is_number_integer() ||
                    !input["answers"].is_array())
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid submission data."
                    );
                    return;
                }

                int attemptId = input["attempt_id"].get<int>();

                json submittedAnswers = input["answers"];

                if (attemptId <= 0 || submittedAnswers.size() != 10)
                {
                    sendApiError(
                        res,
                        400,
                        "Please submit all 10 answers."
                    );
                    return;
                }

                // 3. Database connection
                auto connection = connectTechnicalDatabase();

                connection->setAutoCommit(false);

                try
                {
                    // 4. Verify attempt ownership
                    std::unique_ptr<sql::PreparedStatement> attemptStmt(
                        connection->prepareStatement(
                            "SELECT attempt_id, completed_at "
                            "FROM mcq_attempts "
                            "WHERE attempt_id = ? AND candidate_id = ? "
                            "FOR UPDATE"
                        )
                    );

                    attemptStmt->setInt(1, attemptId);
                    attemptStmt->setInt(2, candidateId);

                    std::unique_ptr<sql::ResultSet> attemptResult(
                        attemptStmt->executeQuery()
                    );

                    if (!attemptResult->next())
                    {
                        throw std::runtime_error(
                            "Invalid MCQ attempt."
                        );
                    }

                    if (!attemptResult->isNull("completed_at"))
                    {
                        throw std::runtime_error(
                            "This MCQ test has already been submitted."
                        );
                    }

                    // 5. Validate submitted answers
                    std::vector<int> questionIds;
                    std::vector<std::string> selectedOptions;

                    std::set<int> uniqueQuestionIds;

                    for (const auto& answer : submittedAnswers)
                    {
                        if (!answer.is_object() ||
                            !answer.contains("question_id") ||
                            !answer.contains("selected_option") ||
                            !answer["question_id"].is_number_integer() ||
                            !answer["selected_option"].is_string())
                        {
                            throw std::runtime_error(
                                "Invalid answer format."
                            );
                        }

                        int questionId =
                            answer["question_id"].get<int>();

                        std::string selectedOption =
                            answer["selected_option"].get<std::string>();

                        if (questionId <= 0 ||
                            (selectedOption != "A" &&
                             selectedOption != "B" &&
                             selectedOption != "C" &&
                             selectedOption != "D"))
                        {
                            throw std::runtime_error(
                                "Invalid question ID or selected option."
                            );
                        }

                        if (!uniqueQuestionIds.insert(questionId).second)
                        {
                            throw std::runtime_error(
                                "Duplicate question submitted."
                            );
                        }

                        questionIds.push_back(questionId);
                        selectedOptions.push_back(selectedOption);
                    }

                    // 6. Check answers and create answer review
                    int correctAnswers = 0;
                    int wrongAnswers = 0;

                    json answerReview = json::array();

                    for (size_t i = 0; i < questionIds.size(); i++)
                    {
                        std::unique_ptr<sql::PreparedStatement> checkStmt(
                            connection->prepareStatement(
                                "SELECT q.correct_option, q.question_text, "
                                "q.option_a, q.option_b, q.option_c, q.option_d "
                                "FROM mcq_attempt_questions aq "
                                "INNER JOIN mcq_questions q "
                                "ON aq.question_id = q.question_id "
                                "WHERE aq.attempt_id = ? "
                                "AND aq.question_id = ?"
                            )
                        );

                        checkStmt->setInt(1, attemptId);
                        checkStmt->setInt(2, questionIds[i]);

                        std::unique_ptr<sql::ResultSet> checkResult(
                            checkStmt->executeQuery()
                        );

                        if (!checkResult->next())
                        {
                            throw std::runtime_error(
                                "A submitted question does not belong to this attempt."
                            );
                        }

                        std::string correctOption =
                            checkResult->getString("correct_option");

                        std::string questionText =
                            checkResult->getString("question_text");

                        std::string optionA =
                            checkResult->getString("option_a");

                        std::string optionB =
                            checkResult->getString("option_b");

                        std::string optionC =
                            checkResult->getString("option_c");

                        std::string optionD =
                            checkResult->getString("option_d");

                        std::string selectedOption = selectedOptions[i];

                        bool isCorrect =
                            (selectedOption == correctOption);

                        if (isCorrect)
                            correctAnswers++;
                        else
                            wrongAnswers++;

                        // Get selected answer text
                        std::string selectedAnswer;

                        if (selectedOption == "A")
                            selectedAnswer = optionA;
                        else if (selectedOption == "B")
                            selectedAnswer = optionB;
                        else if (selectedOption == "C")
                            selectedAnswer = optionC;
                        else
                            selectedAnswer = optionD;

                        // Get correct answer text
                        std::string correctAnswer;

                        if (correctOption == "A")
                            correctAnswer = optionA;
                        else if (correctOption == "B")
                            correctAnswer = optionB;
                        else if (correctOption == "C")
                            correctAnswer = optionC;
                        else if (correctOption == "D")
                            correctAnswer = optionD;
                        else
                        {
                            throw std::runtime_error(
                                "Invalid correct option in question bank."
                            );
                        }

                        // Prepare question-wise review
                        json review;

                        review["question_id"] = questionIds[i];
                        review["question_text"] = questionText;
                        review["selected_option"] = selectedOption;
                        review["selected_answer"] = selectedAnswer;
                        review["correct_option"] = correctOption;
                        review["correct_answer"] = correctAnswer;
                        review["is_correct"] = isCorrect;

                        answerReview.push_back(review);

                        // Save submitted answer
                        std::unique_ptr<sql::PreparedStatement> insertStmt(
                            connection->prepareStatement(
                                "INSERT INTO mcq_answers "
                                "(attempt_id, question_id, selected_option, is_correct) "
                                "VALUES (?, ?, ?, ?)"
                            )
                        );

                        insertStmt->setInt(1, attemptId);
                        insertStmt->setInt(2, questionIds[i]);
                        insertStmt->setString(3, selectedOption);
                        insertStmt->setBoolean(4, isCorrect);

                        insertStmt->executeUpdate();
                    }

                    // 7. Calculate score and percentage
                    int totalQuestions =
                        static_cast<int>(questionIds.size());

                    double percentage =
                        (static_cast<double>(correctAnswers) /
                         totalQuestions) * 100.0;

                    // 8. Update MCQ attempt
                    std::unique_ptr<sql::PreparedStatement> updateStmt(
                        connection->prepareStatement(
                            "UPDATE mcq_attempts "
                            "SET score = ?, completed_at = NOW() "
                            "WHERE attempt_id = ? AND candidate_id = ?"
                        )
                    );

                    updateStmt->setInt(1, correctAnswers);
                    updateStmt->setInt(2, attemptId);
                    updateStmt->setInt(3, candidateId);

                    updateStmt->executeUpdate();

                    // 9. Commit transaction
                    connection->commit();
                    connection->setAutoCommit(true);

                    // 10. Return complete result
                    json output;

                    output["success"] = true;
                    output["message"] =
                        "MCQ test submitted successfully.";

                    output["attempt_id"] = attemptId;
                    output["total_questions"] = totalQuestions;
                    output["correct_answers"] = correctAnswers;
                    output["wrong_answers"] = wrongAnswers;
                    output["score"] = correctAnswers;
                    output["percentage"] = percentage;

                    output["answer_review"] = answerReview;

                    sendApiSuccess(res, output);
                }
                catch (const sql::SQLException& e)
                {
                    connection->rollback();
                    connection->setAutoCommit(true);

                    std::cerr
                        << "MCQ database error: "
                        << e.what()
                        << std::endl;

                    sendApiError(
                        res,
                        500,
                        "Database error while submitting MCQ test."
                    );
                }
                catch (const std::exception& e)
                {
                    connection->rollback();
                    connection->setAutoCommit(true);

                    sendApiError(
                        res,
                        400,
                        e.what()
                    );
                }
            }
            catch (const json::exception& e)
            {
                sendApiError(
                    res,
                    400,
                    std::string("Invalid JSON: ") + e.what()
                );
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "MCQ submission error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to submit MCQ assessment."
                );
            }
        }
    );

    // ======================================
    // GET TECHNICAL QUESTIONS API
    // ======================================

    server.Get(
        "/api/technical-questions",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in before starting a technical interview."
                    );
                    return;
                }

                if (!req.has_param("subject"))
                {
                    sendApiError(
                        res,
                        400,
                        "Technical subject is required."
                    );
                    return;
                }

                const std::string subject =
                    req.get_param_value("subject");

                if (!isValidTechnicalSubject(subject))
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid technical subject."
                    );
                    return;
                }

                auto connection = connectTechnicalDatabase();

                std::unique_ptr<sql::PreparedStatement> statement(
                    connection->prepareStatement(
                        "SELECT question_id, question_text "
                        "FROM technical_questions "
                        "WHERE subject = ? "
                        "ORDER BY RAND() LIMIT 5"
                    )
                );

                statement->setString(1, subject);

                std::unique_ptr<sql::ResultSet> result(
                    statement->executeQuery()
                );

                Interview interview(
                    getAuthenticatedCandidateId(req),
                    subject
                );

                json questions = json::array();

                while (result->next())
                {
                    int questionId =
                        result->getInt("question_id");

                    std::string questionText =
                        result->getString("question_text");

                    auto question =
                        std::make_unique<TheoryQuestion>(
                            questionId,
                            questionText
                        );

                    interview.addQuestion(
                        std::move(question)
                    );

                    json item;
                    item["question_id"] = questionId;
                    item["question_text"] = questionText;

                    questions.push_back(item);
                }

                if (interview.getQuestionCount() != 5)
                {
                    sendApiError(
                        res,
                        404,
                        "Five questions are not available for this subject."
                    );
                    return;
                }

                json output;
                output["success"] = true;
                output["subject"] = subject;
                output["questions"] = questions;

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Technical questions error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to load technical questions."
                );
            }
        }
    );

    // ======================================
    // TECHNICAL BATCH FEEDBACK API
    // ======================================

    server.Post(
        "/api/technical-feedback-batch",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in before submitting answers."
                    );
                    return;
                }

                json body = json::parse(req.body);

                if (!body.contains("subject") ||
                    !body["subject"].is_string() ||
                    !body.contains("answers") ||
                    !body["answers"].is_array())
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid technical interview request."
                    );
                    return;
                }

                const std::string subject =
                    body["subject"].get<std::string>();

                if (!isValidTechnicalSubject(subject))
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid technical subject."
                    );
                    return;
                }

                if (body["answers"].size() != 5)
                {
                    sendApiError(
                        res,
                        400,
                        "Exactly five answers are required."
                    );
                    return;
                }

                auto connection = connectTechnicalDatabase();

                Interview interview(
                    getAuthenticatedCandidateId(req),
                    subject
                );

                std::vector<InterviewAnswer> geminiAnswers;
                std::vector<int> questionIds;
                std::vector<std::string> candidateAnswers;

                std::set<int> uniqueQuestionIds;

                // Validate question IDs and retrieve trusted
                // question text from the database.
                for (const auto& item : body["answers"])
                {
                    if (!item.is_object() ||
                        !item.contains("question_id") ||
                        !item["question_id"].is_number_integer() ||
                        !item.contains("answer") ||
                        !item["answer"].is_string())
                    {
                        sendApiError(
                            res,
                            400,
                            "Each answer must contain a valid question_id and answer."
                        );
                        return;
                    }

                    int questionId =
                        item["question_id"].get<int>();

                    std::string candidateAnswer =
                        item["answer"].get<std::string>();

                    if (questionId <= 0 ||
                        !uniqueQuestionIds.insert(questionId).second)
                    {
                        sendApiError(
                            res,
                            400,
                            "Invalid or duplicate question ID."
                        );
                        return;
                    }

                    if (candidateAnswer.empty())
                    {
                        sendApiError(
                            res,
                            400,
                            "All five answers must be completed."
                        );
                        return;
                    }

                    std::unique_ptr<sql::PreparedStatement> questionStatement(
                        connection->prepareStatement(
                            "SELECT question_id, question_text "
                            "FROM technical_questions "
                            "WHERE question_id = ? AND subject = ?"
                        )
                    );

                    questionStatement->setInt(1, questionId);
                    questionStatement->setString(2, subject);

                    std::unique_ptr<sql::ResultSet> questionResult(
                        questionStatement->executeQuery()
                    );

                    if (!questionResult->next())
                    {
                        sendApiError(
                            res,
                            400,
                            "A submitted question does not belong to this subject."
                        );
                        return;
                    }

                    std::string questionText =
                        questionResult->getString("question_text");

                    interview.addQuestion(
                        std::make_unique<TheoryQuestion>(
                            questionId,
                            questionText
                        )
                    );

                    questionIds.push_back(questionId);
                    candidateAnswers.push_back(candidateAnswer);

                    geminiAnswers.push_back({
                        questionText,
                        candidateAnswer
                    });
                }

                if (interview.getQuestionCount() != 5)
                {
                    sendApiError(
                        res,
                        400,
                        "Five valid questions are required."
                    );
                    return;
                }

                // Generate feedback before saving the attempt.
                std::vector<std::string> feedback =
                    generateGeminiBatchFeedback(geminiAnswers);

                if (feedback.size() != 5)
                {
                    throw std::runtime_error(
                        "Gemini returned an unexpected feedback count."
                    );
                }

                // Save the attempt and answers together.
                connection->setAutoCommit(false);

                try
                {
                    std::unique_ptr<sql::PreparedStatement> attemptStatement(
                        connection->prepareStatement(
                            "INSERT INTO technical_interview_attempts "
                            "(candidate_id, subject) VALUES (?, ?)"
                        )
                    );

                    attemptStatement->setInt(
                        1,
                        interview.getCandidateId()
                    );

                    attemptStatement->setString(
                        2,
                        interview.getSubject()
                    );

                    attemptStatement->executeUpdate();

                    int attemptId = 0;

                    std::unique_ptr<sql::Statement> idStatement(
                        connection->createStatement()
                    );

                    std::unique_ptr<sql::ResultSet> idResult(
                        idStatement->executeQuery(
                            "SELECT LAST_INSERT_ID() AS attempt_id"
                        )
                    );

                    if (idResult->next())
                    {
                        attemptId =
                            idResult->getInt("attempt_id");
                    }

                    if (attemptId <= 0)
                    {
                        throw std::runtime_error(
                            "Could not retrieve the interview attempt ID."
                        );
                    }

                    for (std::size_t i = 0; i < 5; ++i)
                    {
                        std::unique_ptr<sql::PreparedStatement> answerStatement(
                            connection->prepareStatement(
                                "INSERT INTO technical_answers "
                                "(attempt_id, question_id, candidate_answer, gemini_feedback) "
                                "VALUES (?, ?, ?, ?)"
                            )
                        );

                        answerStatement->setInt(1, attemptId);
                        answerStatement->setInt(2, questionIds[i]);
                        answerStatement->setString(3, candidateAnswers[i]);
                        answerStatement->setString(4, feedback[i]);

                        answerStatement->executeUpdate();
                    }

                    std::unique_ptr<sql::PreparedStatement> completedStatement(
                        connection->prepareStatement(
                            "UPDATE technical_interview_attempts "
                            "SET completed_at = CURRENT_TIMESTAMP "
                            "WHERE attempt_id = ?"
                        )
                    );

                    completedStatement->setInt(1, attemptId);
                    completedStatement->executeUpdate();

                    connection->commit();
                    connection->setAutoCommit(true);
                }
                catch (...)
                {
                    connection->rollback();
                    connection->setAutoCommit(true);
                    throw;
                }

                json output;
                output["success"] = true;
                output["feedback"] = feedback;

                sendApiSuccess(res, output);
            }
            catch (const json::exception&)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid JSON request."
                );
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Technical feedback error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to generate or save technical interview feedback."
                );
            }
        }
    );


    // ======================================
    // MY RESULTS - MCQ RESULTS API
    // ======================================

    server.Get(
        "/api/my-mcq-results",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(res, 401, "Please log in.");
                    return;
                }

                int candidateId = getAuthenticatedCandidateId(req);

                auto connection = connectTechnicalDatabase();

                std::unique_ptr<sql::PreparedStatement> statement(
                    connection->prepareStatement(
                        "SELECT "
                        "a.attempt_id, "
                        "a.subject, "
                        "a.total_questions, "
                        "a.started_at, "
                        "a.completed_at, "
                        "COUNT(ans.answer_id) AS answered_questions, "
                        "COALESCE(SUM(ans.is_correct), 0) AS correct_answers "
                        "FROM mcq_attempts a "
                        "LEFT JOIN mcq_answers ans "
                        "ON a.attempt_id = ans.attempt_id "
                        "WHERE a.candidate_id = ? "
                        "GROUP BY a.attempt_id, a.subject, "
                        "a.total_questions, a.started_at, a.completed_at "
                        "ORDER BY a.started_at DESC"
                    )
                );

                statement->setInt(1, candidateId);

                std::unique_ptr<sql::ResultSet> result(
                    statement->executeQuery()
                );

                json attempts = json::array();

                while (result->next())
                {
                    int totalQuestions =
                        result->getInt("total_questions");

                    int answeredQuestions =
                        result->getInt("answered_questions");

                    int correctAnswers =
                        result->getInt("correct_answers");

                    double percentage = 0.0;

                    if (totalQuestions > 0)
                    {
                        percentage =
                            (static_cast<double>(correctAnswers) /
                             totalQuestions) * 100.0;
                    }

                    json item;

                    item["attempt_id"] =
                        result->getInt("attempt_id");

                    item["subject"] =
                        result->getString("subject");

                    item["total_questions"] = totalQuestions;
                    item["answered_questions"] = answeredQuestions;
                    item["correct_answers"] = correctAnswers;
                    item["wrong_answers"] =
                        answeredQuestions - correctAnswers;

                    item["percentage"] = percentage;

                    item["started_at"] =
                        result->getString("started_at");

                    item["completed_at"] =
                        result->isNull("completed_at")
                        ? json(nullptr)
                        : json(result->getString("completed_at"));

                    item["status"] =
                        result->isNull("completed_at")
                        ? "Incomplete"
                        : "Completed";

                    attempts.push_back(item);
                }

                json output;

                output["success"] = true;
                output["attempts"] = attempts;
                output["total_attempts"] = attempts.size();

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "MCQ results error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to load MCQ results."
                );
            }
        }
    );


    // ======================================
    // MY RESULTS - TECHNICAL RESULTS API
    // ======================================

    server.Get(
        "/api/my-technical-results",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(res, 401, "Please log in.");
                    return;
                }

                int candidateId = getAuthenticatedCandidateId(req);

                auto connection = connectTechnicalDatabase();

                std::unique_ptr<sql::PreparedStatement> attemptStatement(
                    connection->prepareStatement(
                        "SELECT attempt_id, subject, started_at, completed_at "
                        "FROM technical_interview_attempts "
                        "WHERE candidate_id = ? "
                        "ORDER BY started_at DESC"
                    )
                );

                attemptStatement->setInt(1, candidateId);

                std::unique_ptr<sql::ResultSet> attemptResult(
                    attemptStatement->executeQuery()
                );

                json attempts = json::array();

                while (attemptResult->next())
                {
                    int attemptId =
                        attemptResult->getInt("attempt_id");

                    json item;

                    item["attempt_id"] = attemptId;
                    item["subject"] =
                        attemptResult->getString("subject");

                    item["started_at"] =
                        attemptResult->getString("started_at");

                    item["completed_at"] =
                        attemptResult->isNull("completed_at")
                        ? json(nullptr)
                        : json(attemptResult->getString("completed_at"));

                    item["status"] =
                        attemptResult->isNull("completed_at")
                        ? "Incomplete"
                        : "Completed";

                    // Retrieve questions, answers and Gemini feedback.

                    std::unique_ptr<sql::PreparedStatement> answerStatement(
                        connection->prepareStatement(
                            "SELECT "
                            "q.question_text, "
                            "ta.candidate_answer, "
                            "ta.gemini_feedback "
                            "FROM technical_answers ta "
                            "INNER JOIN technical_questions q "
                            "ON ta.question_id = q.question_id "
                            "WHERE ta.attempt_id = ? "
                            "ORDER BY ta.answer_id ASC"
                        )
                    );

                    answerStatement->setInt(1, attemptId);

                    std::unique_ptr<sql::ResultSet> answerResult(
                        answerStatement->executeQuery()
                    );

                    json answers = json::array();

                    while (answerResult->next())
                    {
                        json answer;

                        answer["question"] =
                            answerResult->getString("question_text");

                        answer["candidate_answer"] =
                            answerResult->getString("candidate_answer");

                        answer["gemini_feedback"] =
                            answerResult->isNull("gemini_feedback")
                            ? ""
                            : answerResult->getString("gemini_feedback");

                        answers.push_back(answer);
                    }

                    item["answers"] = answers;
                    item["total_answers"] = answers.size();

                    attempts.push_back(item);
                }

                json output;

                output["success"] = true;
                output["attempts"] = attempts;
                output["total_attempts"] = attempts.size();

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Technical results error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to load technical interview results."
                );
            }
        }
    );

    // ======================================
    // GET CODING QUESTIONS API
    // ======================================

    server.Get(
        "/api/coding-questions",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                // Check candidate login
                if (!isCandidateAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in before accessing coding questions."
                    );
                    return;
                }

                // Read difficulty filter
                std::string difficulty = "All";

                if (req.has_param("difficulty"))
                {
                    difficulty = req.get_param_value("difficulty");
                }

                if (
                    difficulty != "All" &&
                    difficulty != "Easy" &&
                    difficulty != "Medium" &&
                    difficulty != "Hard"
                )
                {
                    sendApiError(
                        res,
                        400,
                        "Invalid difficulty level."
                    );
                    return;
                }

                // Connect to existing database
                auto connection = connectTechnicalDatabase();

                std::string query =
                    "SELECT question_id, title, description, "
                    "difficulty, sample_input, sample_output "
                    "FROM coding_questions ";

                if (difficulty != "All")
                {
                    query += "WHERE difficulty = ? ";
                }

                query += "ORDER BY question_id ASC";

                std::unique_ptr<sql::PreparedStatement> statement(
                    connection->prepareStatement(query)
                );

                if (difficulty != "All")
                {
                    statement->setString(1, difficulty);
                }

                std::unique_ptr<sql::ResultSet> result(
                    statement->executeQuery()
                );

                json questions = json::array();

                while (result->next())
                {
                    json item;

                    item["question_id"] =
                        result->getInt("question_id");

                    item["title"] =
                        result->getString("title");

                    item["description"] =
                        result->getString("description");

                    item["difficulty"] =
                        result->getString("difficulty");

                    item["sample_input"] =
                        result->getString("sample_input");

                    item["sample_output"] =
                        result->getString("sample_output");

                    questions.push_back(item);
                }

                json output;

                output["success"] = true;
                output["total_questions"] = questions.size();
                output["questions"] = questions;

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Coding questions API error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to fetch coding questions."
                );
            }
        }
    );

    // ======================================
    // ADMIN - GET ALL CANDIDATES API
    // ======================================

    server.Get(
        "/api/admin/candidates",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                // Only authenticated admins can view candidates.
                if (!isAdminAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in as Admin."
                    );
                    return;
                }

                auto connection = connectTechnicalDatabase();

                std::unique_ptr<sql::PreparedStatement> statement(
                    connection->prepareStatement(
                       "SELECT candidate_id, full_name, email, "
"phone, created_at, status "
"FROM candidates "
"ORDER BY created_at DESC"
                    )
                );

                std::unique_ptr<sql::ResultSet> result(
                    statement->executeQuery()
                );

                json candidates = json::array();

                while (result->next())
                {
                    json candidate;

                    candidate["candidate_id"] =
                        result->getInt("candidate_id");

                    candidate["full_name"] =
                        result->getString("full_name");

                    candidate["email"] =
                        result->getString("email");

                    candidate["phone"] =
                        result->isNull("phone")
                        ? ""
                        : result->getString("phone");

                    candidate["created_at"] =
                        result->isNull("created_at")
                        ? ""
                        : result->getString("created_at");

                    candidate["status"] =
    result->getString("status");

                    candidates.push_back(candidate);
                }

                json output;

                output["success"] = true;
                output["total_candidates"] = candidates.size();
                output["candidates"] = candidates;

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Get all candidates error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to retrieve candidates."
                );
            }
        }
    );

    // ==========================================
// ADMIN - CANDIDATE PERFORMANCE
// ==========================================

server.Get(
    "/api/admin/candidates/performance",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Verify admin session
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            // Validate candidate ID
            if (!req.has_param("candidate_id"))
            {
                sendApiError(
                    res,
                    400,
                    "Candidate ID is required."
                );
                return;
            }

            int candidateId = 0;

            try
            {
                candidateId = std::stoi(
                    req.get_param_value("candidate_id")
                );
            }
            catch (...)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid candidate ID."
                );
                return;
            }

            if (candidateId <= 0)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid candidate ID."
                );
                return;
            }

            auto connection = connectTechnicalDatabase();

            // Get MCQ attempts
            std::unique_ptr<sql::PreparedStatement> mcqStatement(
                connection->prepareStatement(
                    "SELECT COUNT(*) AS total "
                    "FROM mcq_attempts "
                    "WHERE candidate_id = ?"
                )
            );

            mcqStatement->setInt(1, candidateId);

            std::unique_ptr<sql::ResultSet> mcqResult(
                mcqStatement->executeQuery()
            );

            int mcqAttempts = 0;

            if (mcqResult->next())
            {
                mcqAttempts = mcqResult->getInt("total");
            }

            // Get technical interview attempts
            std::unique_ptr<sql::PreparedStatement> technicalStatement(
                connection->prepareStatement(
                    "SELECT COUNT(*) AS total "
                    "FROM technical_interview_attempts "
                    "WHERE candidate_id = ?"
                )
            );

            technicalStatement->setInt(1, candidateId);

            std::unique_ptr<sql::ResultSet> technicalResult(
                technicalStatement->executeQuery()
            );

            int technicalAttempts = 0;

            if (technicalResult->next())
            {
                technicalAttempts =
                    technicalResult->getInt("total");
            }

            // Prepare response
            json output;

            output["success"] = true;
            output["candidate_id"] = candidateId;
            output["mcq_attempts"] = mcqAttempts;
            output["technical_interview_attempts"] =
                technicalAttempts;

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Candidate performance error: "
                << e.what()
                << std::endl;

            sendApiError(
                res,
                500,
                "Unable to retrieve candidate performance."
            );
        }
    }
);
// ======================================
// ADMIN - GET ALL CANDIDATES API
// ======================================

server.Get(
    "/api/admin/candidates",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            auto connection = connectTechnicalDatabase();

            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "SELECT candidate_id, full_name, email, "
                    "phone, created_at, status "
                    "FROM candidates "
                    "ORDER BY created_at DESC"
                )
            );

            std::unique_ptr<sql::ResultSet> result(
                statement->executeQuery()
            );

            json candidates = json::array();

            while (result->next())
            {
                json candidate;

                candidate["candidate_id"] =
                    result->getInt("candidate_id");

                candidate["full_name"] =
                    result->getString("full_name");

                candidate["email"] =
                    result->getString("email");

                candidate["phone"] =
                    result->isNull("phone")
                    ? ""
                    : result->getString("phone");

                candidate["created_at"] =
                    result->isNull("created_at")
                    ? ""
                    : result->getString("created_at");

                candidate["status"] =
                    result->getString("status");

                candidates.push_back(candidate);
            }

            json output;

            output["success"] = true;
            output["total_candidates"] = candidates.size();
            output["candidates"] = candidates;

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Get candidates error: "
                << e.what() << std::endl;

            sendApiError(
                res,
                500,
                "Unable to retrieve candidates."
            );
        }
    }
);

// ==========================================
// ADMIN - GET ALL MCQ QUESTIONS
// ==========================================

server.Get(
    "/api/admin/mcq-questions",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Admin authentication
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            auto connection = connectTechnicalDatabase();

            // Build query with optional filters
            std::string query =
                "SELECT question_id, subject, question_text, "
                "option_a, option_b, option_c, option_d, "
                "correct_option, created_at "
                "FROM mcq_questions WHERE 1=1";

            bool hasSearch =
                req.has_param("search") &&
                !req.get_param_value("search").empty();

            bool hasSubject =
                req.has_param("subject") &&
                !req.get_param_value("subject").empty();

            if (hasSearch)
            {
                query +=
                    " AND (question_text LIKE ? "
                    "OR subject LIKE ?)";
            }

            if (hasSubject)
            {
                query += " AND subject = ?";
            }

            query += " ORDER BY question_id DESC";

            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(query)
            );

            int parameterIndex = 1;

            // Search filter
            if (hasSearch)
            {
                std::string searchText =
                    "%" + req.get_param_value("search") + "%";

                statement->setString(
                    parameterIndex++,
                    searchText
                );

                statement->setString(
                    parameterIndex++,
                    searchText
                );
            }

            // Subject filter
            if (hasSubject)
            {
                statement->setString(
                    parameterIndex++,
                    req.get_param_value("subject")
                );
            }

            std::unique_ptr<sql::ResultSet> result(
                statement->executeQuery()
            );

            json questions = json::array();

            while (result->next())
            {
                json question;

                question["question_id"] =
                    result->getInt("question_id");

                question["subject"] =
                    result->getString("subject");

                question["question_text"] =
                    result->getString("question_text");

                question["option_a"] =
                    result->getString("option_a");

                question["option_b"] =
                    result->getString("option_b");

                question["option_c"] =
                    result->getString("option_c");

                question["option_d"] =
                    result->getString("option_d");

                question["correct_option"] =
                    result->getString("correct_option");

                question["created_at"] =
                    result->isNull("created_at")
                    ? ""
                    : result->getString("created_at");

                questions.push_back(question);
            }

            json output;

            output["success"] = true;
            output["total_questions"] = questions.size();
            output["questions"] = questions;

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Get admin MCQ questions error: "
                << e.what()
                << std::endl;

            sendApiError(
                res,
                500,
                "Unable to retrieve MCQ questions."
            );
        }
    }
);

// ==========================================
// ADMIN - ADD MCQ QUESTION
// ==========================================

server.Post(
    "/api/admin/mcq-questions",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Verify admin authentication
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            // Validate required parameters
            const std::vector<std::string> requiredFields = {
                "subject",
                "question_text",
                "option_a",
                "option_b",
                "option_c",
                "option_d",
                "correct_option"
            };

            for (const auto& field : requiredFields)
            {
                if (!req.has_param(field))
                {
                    sendApiError(
                        res,
                        400,
                        "Missing required field: " + field
                    );
                    return;
                }

                if (req.get_param_value(field).find_first_not_of(
                        " \t\r\n") == std::string::npos)
                {
                    sendApiError(
                        res,
                        400,
                        "Field cannot be empty: " + field
                    );
                    return;
                }
            }

            // Read form values
            const std::string subject =
                req.get_param_value("subject");

            const std::string questionText =
                req.get_param_value("question_text");

            const std::string optionA =
                req.get_param_value("option_a");

            const std::string optionB =
                req.get_param_value("option_b");

            const std::string optionC =
                req.get_param_value("option_c");

            const std::string optionD =
                req.get_param_value("option_d");

            const std::string correctOption =
                req.get_param_value("correct_option");

            // Validate field lengths
            if (subject.length() > 100 ||
                optionA.length() > 500 ||
                optionB.length() > 500 ||
                optionC.length() > 500 ||
                optionD.length() > 500)
            {
                sendApiError(
                    res,
                    400,
                    "One or more fields exceed the allowed length."
                );
                return;
            }

            // Validate correct answer
            if (correctOption != "A" &&
                correctOption != "B" &&
                correctOption != "C" &&
                correctOption != "D")
            {
                sendApiError(
                    res,
                    400,
                    "Correct option must be A, B, C or D."
                );
                return;
            }

            // Connect to database
            auto connection = connectTechnicalDatabase();

            // Insert question
            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "INSERT INTO mcq_questions "
                    "(subject, question_text, option_a, option_b, "
                    "option_c, option_d, correct_option) "
                    "VALUES (?, ?, ?, ?, ?, ?, ?)"
                )
            );

            statement->setString(1, subject);
            statement->setString(2, questionText);
            statement->setString(3, optionA);
            statement->setString(4, optionB);
            statement->setString(5, optionC);
            statement->setString(6, optionD);
            statement->setString(7, correctOption);

            statement->executeUpdate();

            json output;

            output["success"] = true;
            output["message"] =
                "MCQ question added successfully.";

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Add MCQ question error: "
                << e.what()
                << std::endl;

            sendApiError(
                res,
                500,
                "Unable to add MCQ question."
            );
        }
    }
);

// ==========================================
// ADMIN - UPDATE MCQ QUESTION
// ==========================================

server.Post(
    "/api/admin/mcq-questions/update",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Verify admin authentication
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            // Validate required fields
            const std::vector<std::string> fields = {
                "question_id",
                "subject",
                "question_text",
                "option_a",
                "option_b",
                "option_c",
                "option_d",
                "correct_option"
            };

            for (const auto& field : fields)
            {
                if (!req.has_param(field) ||
                    req.get_param_value(field).find_first_not_of(
                        " \t\r\n") == std::string::npos)
                {
                    sendApiError(
                        res,
                        400,
                        "Missing or empty field: " + field
                    );
                    return;
                }
            }

            // Parse question ID
            int questionId = 0;

            try
            {
                std::string idText =
                    req.get_param_value("question_id");

                size_t parsedLength = 0;

                questionId = std::stoi(idText, &parsedLength);

                if (parsedLength != idText.length() ||
                    questionId <= 0)
                {
                    throw std::invalid_argument("Invalid ID");
                }
            }
            catch (...)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid question ID."
                );
                return;
            }

            // Read question fields
            const std::string subject =
                req.get_param_value("subject");

            const std::string questionText =
                req.get_param_value("question_text");

            const std::string optionA =
                req.get_param_value("option_a");

            const std::string optionB =
                req.get_param_value("option_b");

            const std::string optionC =
                req.get_param_value("option_c");

            const std::string optionD =
                req.get_param_value("option_d");

            const std::string correctOption =
                req.get_param_value("correct_option");

            // Validate field lengths
            if (subject.length() > 100 ||
                optionA.length() > 500 ||
                optionB.length() > 500 ||
                optionC.length() > 500 ||
                optionD.length() > 500)
            {
                sendApiError(
                    res,
                    400,
                    "One or more fields exceed the allowed length."
                );
                return;
            }

            // Validate correct answer
            if (correctOption != "A" &&
                correctOption != "B" &&
                correctOption != "C" &&
                correctOption != "D")
            {
                sendApiError(
                    res,
                    400,
                    "Correct option must be A, B, C or D."
                );
                return;
            }

            auto connection = connectTechnicalDatabase();

            // Check whether the question exists
            std::unique_ptr<sql::PreparedStatement> checkStatement(
                connection->prepareStatement(
                    "SELECT question_id FROM mcq_questions "
                    "WHERE question_id = ?"
                )
            );

            checkStatement->setInt(1, questionId);

            std::unique_ptr<sql::ResultSet> checkResult(
                checkStatement->executeQuery()
            );

            if (!checkResult->next())
            {
                sendApiError(
                    res,
                    404,
                    "Question not found."
                );
                return;
            }

            // Update question
            std::unique_ptr<sql::PreparedStatement> updateStatement(
                connection->prepareStatement(
                    "UPDATE mcq_questions SET "
                    "subject = ?, "
                    "question_text = ?, "
                    "option_a = ?, "
                    "option_b = ?, "
                    "option_c = ?, "
                    "option_d = ?, "
                    "correct_option = ? "
                    "WHERE question_id = ?"
                )
            );

            updateStatement->setString(1, subject);
            updateStatement->setString(2, questionText);
            updateStatement->setString(3, optionA);
            updateStatement->setString(4, optionB);
            updateStatement->setString(5, optionC);
            updateStatement->setString(6, optionD);
            updateStatement->setString(7, correctOption);
            updateStatement->setInt(8, questionId);

            updateStatement->executeUpdate();

            json output;

            output["success"] = true;
            output["message"] =
                "MCQ question updated successfully.";

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Update MCQ question error: "
                << e.what()
                << std::endl;

            sendApiError(
                res,
                500,
                "Unable to update MCQ question."
            );
        }
    }
);

// ==========================================
// ADMIN - DELETE MCQ QUESTION
// ==========================================

server.Post(
    "/api/admin/mcq-questions/delete",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            // Verify admin authentication
            if (!isAdminAuthenticated(req))
            {
                sendApiError(
                    res,
                    401,
                    "Please log in as Admin."
                );
                return;
            }

            // Validate question ID
            if (!req.has_param("question_id"))
            {
                sendApiError(
                    res,
                    400,
                    "Question ID is required."
                );
                return;
            }

            int questionId = 0;

            try
            {
                std::string idText =
                    req.get_param_value("question_id");

                size_t parsedLength = 0;

                questionId = std::stoi(
                    idText,
                    &parsedLength
                );

                if (parsedLength != idText.length() ||
                    questionId <= 0)
                {
                    throw std::invalid_argument(
                        "Invalid question ID"
                    );
                }
            }
            catch (...)
            {
                sendApiError(
                    res,
                    400,
                    "Invalid question ID."
                );
                return;
            }

            auto connection = connectTechnicalDatabase();

            // Check whether question exists
            std::unique_ptr<sql::PreparedStatement> checkStatement(
                connection->prepareStatement(
                    "SELECT question_id FROM mcq_questions "
                    "WHERE question_id = ?"
                )
            );

            checkStatement->setInt(1, questionId);

            std::unique_ptr<sql::ResultSet> checkResult(
                checkStatement->executeQuery()
            );

            if (!checkResult->next())
            {
                sendApiError(
                    res,
                    404,
                    "Question not found."
                );
                return;
            }

            // Check whether question has been used
            std::unique_ptr<sql::PreparedStatement> usageStatement(
                connection->prepareStatement(
                    "SELECT COUNT(*) AS total "
                    "FROM mcq_attempt_questions "
                    "WHERE question_id = ?"
                )
            );

            usageStatement->setInt(1, questionId);

            std::unique_ptr<sql::ResultSet> usageResult(
                usageStatement->executeQuery()
            );

            int usageCount = 0;

            if (usageResult->next())
            {
                usageCount = usageResult->getInt("total");
            }

            // Protect historical MCQ attempts
            if (usageCount > 0)
            {
                sendApiError(
                    res,
                    409,
                    "This question has already been used "
                    "in an MCQ attempt and cannot be deleted."
                );
                return;
            }

            // Delete unused question
            std::unique_ptr<sql::PreparedStatement> deleteStatement(
                connection->prepareStatement(
                    "DELETE FROM mcq_questions "
                    "WHERE question_id = ?"
                )
            );

            deleteStatement->setInt(1, questionId);

            int affectedRows =
                deleteStatement->executeUpdate();

            if (affectedRows != 1)
            {
                sendApiError(
                    res,
                    500,
                    "Unable to delete question."
                );
                return;
            }

            json output;

            output["success"] = true;
            output["message"] =
                "Question deleted successfully.";

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Delete MCQ question error: "
                << e.what()
                << std::endl;

            sendApiError(
                res,
                500,
                "Unable to delete MCQ question."
            );
        }
    }
);



// ======================================
// ADMIN - UPDATE CANDIDATE STATUS API
// ======================================

server.Post(
    "/api/admin/candidates/status",
    [](const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            if (!isAdminAuthenticated(req))
            {
                sendApiError(res, 401, "Please log in as Admin.");
                return;
            }

            if (!req.has_param("candidate_id") ||
                !req.has_param("status"))
            {
                sendApiError(res, 400, "Candidate ID and status are required.");
                return;
            }

            int candidateId = 0;

            try
            {
                candidateId = std::stoi(
                    req.get_param_value("candidate_id")
                );
            }
            catch (...)
            {
                sendApiError(res, 400, "Invalid candidate ID.");
                return;
            }

            std::string status =
                req.get_param_value("status");

            if (candidateId <= 0 ||
                (status != "Active" && status != "Inactive"))
            {
                sendApiError(res, 400, "Invalid candidate details.");
                return;
            }

            auto connection = connectTechnicalDatabase();

            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "UPDATE candidates SET status = ? "
                    "WHERE candidate_id = ?"
                )
            );

            statement->setString(1, status);
            statement->setInt(2, candidateId);

            int updatedRows = statement->executeUpdate();

            if (updatedRows == 0)
            {
                sendApiError(res, 404, "Candidate not found.");
                return;
            }

            json output;
            output["success"] = true;
            output["message"] =
                status == "Active"
                ? "Candidate activated successfully."
                : "Candidate deactivated successfully.";

            sendApiSuccess(res, output);
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "Update candidate status error: "
                << e.what() << std::endl;

            sendApiError(
                res,
                500,
                "Unable to update candidate status."
            );
        }
    }
);


    // ======================================
    // ADMIN DASHBOARD API
    // ======================================

    server.Get(
        "/api/admin/dashboard",
        [](const httplib::Request& req, httplib::Response& res)
        {
            try
            {
                // Only authenticated admins can access dashboard data.
                if (!isAdminAuthenticated(req))
                {
                    sendApiError(
                        res,
                        401,
                        "Please log in as Admin."
                    );
                    return;
                }

                auto connection = connectTechnicalDatabase();

                // --------------------------------------
                // 1. DASHBOARD STATISTICS
                // --------------------------------------

                std::unique_ptr<sql::Statement> statsStatement(
                    connection->createStatement()
                );

                std::unique_ptr<sql::ResultSet> statsResult(
                    statsStatement->executeQuery(
                        "SELECT "
                        "(SELECT COUNT(*) FROM candidates) AS total_candidates, "
                        "(SELECT COUNT(*) FROM mcq_questions) + "
                        "(SELECT COUNT(*) FROM technical_questions) + "
                        "(SELECT COUNT(*) FROM coding_questions) AS total_questions, "
                        "(SELECT COUNT(*) FROM mcq_attempts) + "
                        "(SELECT COUNT(*) FROM technical_interview_attempts) "
                        "AS total_attempts, "
                        "(SELECT COUNT(*) FROM mcq_attempts "
                        "WHERE completed_at IS NOT NULL) + "
                        "(SELECT COUNT(*) FROM technical_interview_attempts "
                        "WHERE completed_at IS NOT NULL) "
                        "AS completed_interviews"
                    )
                );

                json output;

                output["success"] = true;

                if (statsResult->next())
                {
                    output["stats"]["total_candidates"] =
                        statsResult->getInt("total_candidates");

                    output["stats"]["total_questions"] =
                        statsResult->getInt("total_questions");

                    output["stats"]["total_attempts"] =
                        statsResult->getInt("total_attempts");

                    output["stats"]["completed_interviews"] =
                        statsResult->getInt("completed_interviews");
                }

                // --------------------------------------
                // 2. RECENT CANDIDATES
                // --------------------------------------

               std::unique_ptr<sql::PreparedStatement> candidateStatement(
    connection->prepareStatement(
        "SELECT candidate_id, full_name, email, phone, created_at "
        "FROM candidates "
        "ORDER BY created_at DESC "
        "LIMIT 5"
    )
);

                std::unique_ptr<sql::ResultSet> candidateResult(
                    candidateStatement->executeQuery()
                );

                json candidates = json::array();

                while (candidateResult->next())
                {
                    json candidate;

                    candidate["candidate_id"] =
                        candidateResult->getInt("candidate_id");

                    candidate["full_name"] =
                        candidateResult->getString("full_name");

                    candidate["email"] =
                        candidateResult->getString("email");
                         candidate["phone"] =
                          candidateResult->getString("phone");
                             candidate["created_at"] =
                              candidateResult->getString("created_at");


                    candidate["status"] = "Registered";

                    candidates.push_back(candidate);
                }

                output["recent_candidates"] = candidates;

                // --------------------------------------
                // 3. RECENT INTERVIEW ACTIVITY
                // --------------------------------------

                std::unique_ptr<sql::Statement> activityStatement(
                    connection->createStatement()
                );

                std::unique_ptr<sql::ResultSet> activityResult(
                    activityStatement->executeQuery(
                        "SELECT * FROM ("

                        "SELECT "
                        "'MCQ Interview' AS activity_type, "
                        "c.full_name AS candidate_name, "
                        "a.started_at AS activity_time, "
                        "CASE "
                        "WHEN a.completed_at IS NOT NULL THEN 'Completed' "
                        "ELSE 'In Progress' "
                        "END AS status "
                        "FROM mcq_attempts a "
                        "INNER JOIN candidates c "
                        "ON a.candidate_id = c.candidate_id "

                        "UNION ALL "

                        "SELECT "
                        "'Technical Interview' AS activity_type, "
                        "c.full_name AS candidate_name, "
                        "a.started_at AS activity_time, "
                        "CASE "
                        "WHEN a.completed_at IS NOT NULL THEN 'Completed' "
                        "ELSE 'In Progress' "
                        "END AS status "
                        "FROM technical_interview_attempts a "
                        "INNER JOIN candidates c "
                        "ON a.candidate_id = c.candidate_id "

                        ") AS activities "
                        "ORDER BY activity_time DESC "
                        "LIMIT 10"
                    )
                );

                json activities = json::array();

                while (activityResult->next())
                {
                    json activity;

                    activity["activity_type"] =
                        activityResult->getString("activity_type");

                    activity["candidate_name"] =
                        activityResult->getString("candidate_name");

                    activity["activity_time"] =
                        activityResult->getString("activity_time");

                    activity["status"] =
                        activityResult->getString("status");

                    activities.push_back(activity);
                }

                output["recent_activities"] = activities;

                sendApiSuccess(res, output);
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "Admin dashboard error: "
                    << e.what()
                    << std::endl;

                sendApiError(
                    res,
                    500,
                    "Unable to load admin dashboard data."
                );
            }
        }
    );


    // ======================================
    // HOME PAGE
    // ======================================

    server.Get(
        "/",
        [](const httplib::Request& req, httplib::Response& res)
        {
            std::ifstream file("templates/index.html");

            if (!file.is_open())
            {
                res.status = 404;
                res.set_content(
                    "Home page not found. Check templates/index.html",
                    "text/plain"
                );
                return;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            res.set_content(
                buffer.str(),
                "text/html; charset=UTF-8"
            );
        }
    );

    // ======================================
    // PROTECTED CANDIDATE DASHBOARD
    // ======================================

    server.Get(
        "/User/user_dashboard.html",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isCandidateAuthenticated(req))
            {
                res.status = 302;
                res.set_header(
                    "Location",
                    "/User/user_login.html"
                );
                return;
            }

            std::ifstream file(
                "templates/User/user_dashboard.html"
            );

            if (!file.is_open())
            {
                res.status = 404;
                res.set_content(
                    "Candidate dashboard not found.",
                    "text/plain"
                );
                return;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            res.set_header("Cache-Control", "no-store");

            res.set_content(
                buffer.str(),
                "text/html; charset=UTF-8"
            );
        }
    );

    // ======================================
    // PROTECTED ADMIN DASHBOARD
    // ======================================

    server.Get(
        "/Admin/admin_dashboard.html",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isAdminAuthenticated(req))
            {
                res.status = 302;
                res.set_header(
                    "Location",
                    "/Admin/admin_login.html"
                );
                return;
            }

            std::ifstream file(
                "templates/Admin/admin_dashboard.html"
            );

            if (!file.is_open())
            {
                res.status = 404;
                res.set_content(
                    "Admin dashboard not found.",
                    "text/plain"
                );
                return;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            res.set_header("Cache-Control", "no-store");

            res.set_content(
                buffer.str(),
                "text/html; charset=UTF-8"
            );
        }
    ); 

    // ======================================
    // PROTECTED MANAGE CANDIDATES PAGE
    // ======================================

    server.Get(
        "/Admin/manage_User.html",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isAdminAuthenticated(req))
            {
                res.status = 302;
                res.set_header(
                    "Location",
                    "/Admin/admin_login.html"
                );
                return;
            }

            std::ifstream file(
                "templates/Admin/manage_User.html"
            );

            if (!file.is_open())
            {
                res.status = 404;
                res.set_content(
                    "Manage Candidates page not found.",
                    "text/plain"
                );
                return;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            res.set_header("Cache-Control", "no-store");

            res.set_content(
                buffer.str(),
                "text/html; charset=UTF-8"
            );
        }
    );

    // ======================================
    // PROTECTED MCQ PAGE
    // ======================================

    server.Get(
        "/User/mcq.html",
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (!isCandidateAuthenticated(req))
            {
                res.status = 302;
                res.set_header(
                    "Location",
                    "/User/user_login.html"
                );
                return;
            }

            std::ifstream file("templates/User/mcq.html");

            if (!file.is_open())
            {
                res.status = 404;
                res.set_content(
                    "MCQ page not found.",
                    "text/plain"
                );
                return;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            res.set_header("Cache-Control", "no-store");

            res.set_content(
                buffer.str(),
                "text/html; charset=UTF-8"
            );
        }
    );
// ======================================
// PROTECTED CODING ROUND PAGE
// ======================================

server.Get(
    "/User/coding.html",
    [](const httplib::Request& req, httplib::Response& res)
    {
        if (!isCandidateAuthenticated(req))
        {
            res.status = 302;
            res.set_header(
                "Location",
                "/User/user_login.html"
            );
            return;
        }

        std::ifstream file(
            "templates/User/coding.html"
        );

        if (!file.is_open())
        {
            res.status = 404;
            res.set_content(
                "Coding Round page not found.",
                "text/plain"
            );
            return;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        res.set_header("Cache-Control", "no-store");

        res.set_content(
            buffer.str(),
            "text/html; charset=UTF-8"
        );
    }
);

    // ======================================
    // STATIC FILES
    // ======================================

    server.set_mount_point("/static", "./static");
    server.set_mount_point("/Admin", "./templates/Admin");
    server.set_mount_point("/User", "./templates/User");

    // ======================================
    // START SERVER
    // ======================================

    std::cout
        << "====================================\n"
        << " AI VIRTUAL INTERVIEW SIMULATOR\n"
        << "====================================\n"
        << "Server: http://127.0.0.1:8080\n"
        << "Press Ctrl+C to stop the server.\n";

    if (!server.listen("127.0.0.1", 8080))
    {
        std::cerr << "Failed to start the server.\n";
        return 1;
    }

    return 0;
}
