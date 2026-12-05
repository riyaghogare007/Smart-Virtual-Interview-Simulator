
#include "GeminiService.h"

#include <thread>
#include <chrono>
#include <windows.h>
#include <winhttp.h>
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <string>
#include <stdexcept>
#include <iostream>

using json = nlohmann::json;

// ======================================
// SEND REQUEST TO GEMINI
// ======================================

static std::string callGemini(
    const std::string& prompt,
    int maxTokens)
{
    const char* apiKey = std::getenv("GEMINI_API_KEY");

    if (apiKey == nullptr || std::string(apiKey).empty())
    {
        throw std::runtime_error(
            "Gemini API key is not configured."
        );
    }

    json part;
    part["text"] = prompt;

    json content;
    content["parts"] = json::array({ part });

    json requestBody;
    requestBody["contents"] = json::array({ content });

    // Gemini generation settings
    json generationConfig;
    generationConfig["maxOutputTokens"] = maxTokens;
    generationConfig["temperature"] = 0.3;
    generationConfig["responseMimeType"] = "application/json";

    requestBody["generationConfig"] = generationConfig;

    std::string body = requestBody.dump();

    const int maxRetries = 2;

    for (int attempt = 0; attempt <= maxRetries; attempt++)
    {
        HINTERNET session = WinHttpOpen(
            L"SmartInterviewSimulator/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        );

        if (!session)
        {
            throw std::runtime_error(
                "Unable to initialize HTTPS connection."
            );
        }

        HINTERNET connection = WinHttpConnect(
            session,
            L"generativelanguage.googleapis.com",
            INTERNET_DEFAULT_HTTPS_PORT,
            0
        );

        if (!connection)
        {
            WinHttpCloseHandle(session);

            throw std::runtime_error(
                "Unable to connect to Gemini."
            );
        }

        HINTERNET request = WinHttpOpenRequest(
            connection,
            L"POST",
            L"/v1beta/models/gemini-2.5-flash:generateContent",
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        );

        if (!request)
        {
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            throw std::runtime_error(
                "Unable to create Gemini request."
            );
        }

        std::wstring headers =
            L"Content-Type: application/json\r\n"
            L"x-goog-api-key: ";

        for (const char* p = apiKey; *p; ++p)
        {
            headers += static_cast<wchar_t>(
                static_cast<unsigned char>(*p)
            );
        }

        headers += L"\r\n";

        BOOL sent = WinHttpSendRequest(
            request,
            headers.c_str(),
            static_cast<DWORD>(headers.length()),
            (LPVOID)body.data(),
            static_cast<DWORD>(body.size()),
            static_cast<DWORD>(body.size()),
            0
        );

        if (!sent || !WinHttpReceiveResponse(request, nullptr))
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            throw std::runtime_error(
                "Gemini request failed. Check your internet connection."
            );
        }

        DWORD statusCode = 0;
        DWORD statusSize = sizeof(statusCode);

        if (!WinHttpQueryHeaders(
            request,
            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,
            &statusCode,
            &statusSize,
            WINHTTP_NO_HEADER_INDEX))
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            throw std::runtime_error(
                "Unable to read Gemini API response status."
            );
        }

        // Read response body
        std::string responseBody;
        DWORD available = 0;

        while (true)
        {
            available = 0;

            if (!WinHttpQueryDataAvailable(request, &available))
                break;

            if (available == 0)
                break;

            std::string chunk(available, '\0');
            DWORD downloaded = 0;

            if (!WinHttpReadData(
                request,
                &chunk[0],
                available,
                &downloaded))
            {
                break;
            }

            chunk.resize(downloaded);
            responseBody += chunk;
        }

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        // Retry temporary server errors
        if (statusCode == 503 && attempt < maxRetries)
        {
            std::this_thread::sleep_for(
                std::chrono::seconds(attempt == 0 ? 1 : 2)
            );

            continue;
        }

        // Handle HTTP errors
        if (statusCode < 200 || statusCode >= 300)
        {
            std::string message =
                "Gemini API returned HTTP error " +
                std::to_string(statusCode) + ".";

            try
            {
                json errorResponse = json::parse(responseBody);

                if (errorResponse.contains("error") &&
                    errorResponse["error"].contains("message"))
                {
                    message = "Gemini API error " +
                        std::to_string(statusCode) + ": " +
                        errorResponse["error"]["message"].get<std::string>();
                }
            }
            catch (...)
            {
                // Keep the HTTP status message.
            }

            throw std::runtime_error(message);
        }

        // Extract Gemini response
        try
        {
            json result = json::parse(responseBody);

            std::string finishReason =
                result.at("candidates")
                      .at(0)
                      .at("finishReason")
                      .get<std::string>();

            std::cout << "Gemini finish reason: "
                      << finishReason << std::endl;

            if (finishReason == "MAX_TOKENS")
            {
                throw std::runtime_error(
                    "Gemini response was truncated. Increase output tokens."
                );
            }

            std::string text =
                result.at("candidates")
                      .at(0)
                      .at("content")
                      .at("parts")
                      .at(0)
                      .at("text")
                      .get<std::string>();

            return text;
        }
        catch (const std::runtime_error&)
        {
            throw;
        }
        catch (...)
        {
            throw std::runtime_error(
                "Unable to read Gemini's response."
            );
        }
    }

    throw std::runtime_error(
        "Gemini is temporarily unavailable. Please try again later."
    );
}


// ======================================
// SINGLE ANSWER FEEDBACK
// ======================================

std::string generateGeminiFeedback(
    const std::string& question,
    const std::string& answer)
{
    try
    {
        std::string prompt =
            "Act as a concise HR interview coach.\n"
            "Evaluate the candidate's answer using simple, friendly language.\n\n"
            "Question: " + question +
            "\nCandidate Answer: " + answer +
            "\n\nReturn JSON with these fields:\n"
            "strengths: one short sentence.\n"
            "improvements: one short sentence.\n"
            "betterAnswer: one example of maximum two sentences.\n"
            "Keep the complete feedback within 60 words. "
            "Do not invent candidate details or experience.";

        std::string response = callGemini(prompt, 500);

        json feedback = json::parse(response);

        return
            "Strengths: " +
            feedback.at("strengths").get<std::string>() +
            "\nImprovements: " +
            feedback.at("improvements").get<std::string>() +
            "\nBetter Answer: " +
            feedback.at("betterAnswer").get<std::string>();
    }
    catch (const std::exception& error)
    {
        return error.what();
    }
}


// ======================================
// BATCH FEEDBACK - ALL ANSWERS IN ONE REQUEST
// ======================================

std::vector<std::string> generateGeminiBatchFeedback(
    const std::vector<InterviewAnswer>& answers)
{
    if (answers.empty())
    {
        throw std::runtime_error(
            "No interview answers were provided."
        );
    }

    json inputAnswers = json::array();

    for (size_t i = 0; i < answers.size(); i++)
    {
        json item;
        item["question"] = answers[i].question;
        item["answer"] = answers[i].answer;

        inputAnswers.push_back(item);
    }

    std::string prompt =
        "Act as a concise and helpful HR interview coach for a student or fresher.\n"
        "Evaluate each candidate answer separately.\n"
        "Use simple, friendly and specific language.\n\n"

        "For every answer, provide:\n"
        "1. Strengths: one short sentence.\n"
        "2. Improvements: one short sentence explaining what is missing or incorrect.\n"
        "3. Better Answer: a natural example of maximum two sentences.\n\n"

        "STRICT RULES:\n"
        "- Keep each feedback within 60 words.\n"
        "- Do not invent candidate details or work experience.\n"
        "- Do not repeat the original question or answer.\n"
        "- Return exactly one feedback item for each input item.\n"
        "- Preserve the original input order.\n"
        "- Return only valid JSON.\n"
        "- Use this exact JSON structure:\n"
        "{\"feedback\":[{\"strengths\":\"...\",\"improvements\":\"...\","
        "\"betterAnswer\":\"...\"}]}\n\n"

        "Interview answers:\n" + inputAnswers.dump();

    // Increased output token limit for five technical answers.
    std::string response = callGemini(prompt, 8192);

    std::cout << "\n========== GEMINI RAW RESPONSE ==========\n";
    std::cout << response << std::endl;
    std::cout << "========== END RESPONSE ==========\n";

    json result;

    try
    {
        result = json::parse(response);
    }
    catch (const json::exception& error)
    {
        throw std::runtime_error(
            std::string("Gemini returned invalid JSON: ") + error.what()
        );
    }

    if (!result.contains("feedback") ||
        !result["feedback"].is_array() ||
        result["feedback"].size() != answers.size())
    {
        throw std::runtime_error(
            "Gemini returned an unexpected number of feedback items."
        );
    }

    std::vector<std::string> feedbackList;

    for (const auto& item : result["feedback"])
    {
        if (!item.is_object() ||
            !item.contains("strengths") ||
            !item.contains("improvements") ||
            !item.contains("betterAnswer") ||
            !item["strengths"].is_string() ||
            !item["improvements"].is_string() ||
            !item["betterAnswer"].is_string())
        {
            throw std::runtime_error(
                "Gemini returned incomplete feedback."
            );
        }

        std::string feedback =
            "Strengths: " +
            item["strengths"].get<std::string>() +
            "\nImprovements: " +
            item["improvements"].get<std::string>() +
            "\nBetter Answer: " +
            item["betterAnswer"].get<std::string>();

        feedbackList.push_back(feedback);
    }

    return feedbackList;
}
