#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <functional>
#include <curl/curl.h>

#include <iostream>

namespace gamelib
{
	class HttpClient
	{
	public:
		using StreamCallback = std::function<void(std::string_view)>;
		static std::string Post(const std::string& url, const std::string& body);
		static void PostWithStreamingCallback(
			const std::string& url,
			const std::string& body,
			StreamCallback onChunk);
		static std::string Get(const std::string& url);
	};
}

#endif