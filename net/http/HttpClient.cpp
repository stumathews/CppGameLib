
#include "HttpClient.h"

#include <exception>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <curl/curl.h>

namespace gamelib
{
    static size_t WriteCallback(char* data, size_t size, size_t nmemb, void* userData)
    {
        const size_t bytes = size * nmemb;

        auto* response = static_cast<std::string*>(userData);
        response->append(data, bytes);

        return bytes;
    }

    std::string HttpClient::Post(const std::string& url, const std::string& body)
    {
        using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

        // This represents the request handle and will be automatically cleaned up when it goes out of scope.
        const CurlHandle curl(curl_easy_init(), &curl_easy_cleanup);
        if (!curl) {
            throw std::runtime_error("Failed to initialize CURL");
        }

        std::string response;

        auto SetCurlOption = [&](CURLoption option, auto value)
        {
            const CURLcode result = curl_easy_setopt(curl.get(), option, value);
            if (result != CURLE_OK) {
                throw std::runtime_error(curl_easy_strerror(result));
            }
        };

        SetCurlOption(CURLOPT_URL, url.c_str());
        SetCurlOption(CURLOPT_POST, 1L);

        SetCurlOption(CURLOPT_POSTFIELDS, body.c_str());
        SetCurlOption(CURLOPT_WRITEFUNCTION, WriteCallback);
        SetCurlOption(CURLOPT_WRITEDATA, &response);
        SetCurlOption(CURLOPT_TIMEOUT, 10L);
        curl_slist* rawHeaders = curl_slist_append(nullptr, "Content-Type: application/json");
        if (!rawHeaders) {
            throw std::runtime_error("Failed to allocate HTTP headers");
        }
        std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(rawHeaders, &curl_slist_free_all);
        SetCurlOption(CURLOPT_HTTPHEADER, headers.get());
        // Perform the operation
        const CURLcode result = curl_easy_perform(curl.get());
        if (result != CURLE_OK) {
            throw std::runtime_error(curl_easy_strerror(result));
        }
        long statusCode = 0;
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &statusCode);
        if (statusCode < 200 || statusCode >= 300)
            throw std::runtime_error("HTTP request failed with status: " + std::to_string(statusCode));
        return response;
    }




    // a function that deals with the chunk and returns true to abort or false to continue to receive chunks
    using StreamCallback = std::function<bool(std::string_view)>;

    struct StreamContext
    {
        StreamCallback callback;
        std::exception_ptr exception;
    };

    static size_t StreamWriteCallback(
        char* data,
        size_t size,
        size_t nmemb,
        void* userdata)
    {
        const size_t bytes = size * nmemb;
        auto* context = static_cast<StreamContext*>(userdata);

        try
        {
            const auto shouldAbort = context->callback(std::string_view(data, bytes));
            if (shouldAbort)
            {
                return 0;
            }

            // continue and wait for next chunk
            return bytes;
        }
        catch (...)
        {
            context->exception = std::current_exception();
            return 0;
        }
    }

    void HttpClient::PostWithStreamingCallback(
        const std::string& url,
        const std::string& body,
        StreamCallback onChunk)
    {
        using CurlHandle =
            std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

        const CurlHandle curl(curl_easy_init(), &curl_easy_cleanup);

        if (!curl)
            throw std::runtime_error("Failed to initialize CURL");

        auto SetCurlOption = [&](CURLoption option, auto value)
        {
            const CURLcode result =
                curl_easy_setopt(curl.get(), option, value);

            if (result != CURLE_OK)
                throw std::runtime_error(curl_easy_strerror(result));
        };

        StreamContext context{std::move(onChunk), nullptr};

        SetCurlOption(CURLOPT_URL, url.c_str());
        SetCurlOption(CURLOPT_POST, 1L);
        SetCurlOption(CURLOPT_POSTFIELDS, body.c_str());
        SetCurlOption(CURLOPT_POSTFIELDSIZE_LARGE,
                      static_cast<curl_off_t>(body.size()));

        SetCurlOption(CURLOPT_WRITEFUNCTION, StreamWriteCallback);
        SetCurlOption(CURLOPT_WRITEDATA, &context);

        // Allow longer-running generation requests.
        SetCurlOption(CURLOPT_TIMEOUT, 0L);

        curl_slist* rawHeaders =
            curl_slist_append(nullptr, "Content-Type: application/json");

        if (!rawHeaders)
            throw std::runtime_error("Failed to allocate HTTP headers");

        std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)>
            headers(rawHeaders, &curl_slist_free_all);

        SetCurlOption(CURLOPT_HTTPHEADER, headers.get());

        const CURLcode result = curl_easy_perform(curl.get());

        if (context.exception)
            std::rethrow_exception(context.exception);

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));

        long statusCode = 0;
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &statusCode);

        if (statusCode < 200 || statusCode >= 300)
            throw std::runtime_error(
                "HTTP request failed with status: " +
                std::to_string(statusCode));
    }


    std::string HttpClient::Get(const std::string& url)
    {
        using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

        // This represents the request handle and will be automatically cleaned up when it goes out of scope.
        const CurlHandle curl(curl_easy_init(), &curl_easy_cleanup);

        if (!curl) {
            throw std::runtime_error("Failed to initialize CURL");
        }

        std::string response;

        auto SetCurlOption = [&](CURLoption option, auto value)
        {
            const CURLcode result = curl_easy_setopt(curl.get(), option, value);

            if (result != CURLE_OK) {
                throw std::runtime_error(curl_easy_strerror(result));
            }
        };

        SetCurlOption(CURLOPT_URL, url.c_str());
        SetCurlOption(CURLOPT_WRITEFUNCTION, WriteCallback);
        SetCurlOption(CURLOPT_WRITEDATA, &response);
        SetCurlOption(CURLOPT_TIMEOUT, 10L);

        curl_slist* rawHeaders = curl_slist_append(nullptr, "Accept: application/json");

        if (!rawHeaders) {
            throw std::runtime_error("Failed to allocate HTTP headers");
        }

        std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(rawHeaders, &curl_slist_free_all);

        SetCurlOption(CURLOPT_HTTPHEADER, headers.get());

        // Perform the operation
        const CURLcode result = curl_easy_perform(curl.get());

        if (result != CURLE_OK) {
            throw std::runtime_error(curl_easy_strerror(result));
        }

        long statusCode = 0;

        curl_easy_getinfo(curl.get(),CURLINFO_RESPONSE_CODE, &statusCode);

        if (statusCode < 200 || statusCode >= 300)
            throw std::runtime_error("HTTP request failed with status: " + std::to_string(statusCode));

        return response;
    }
}
