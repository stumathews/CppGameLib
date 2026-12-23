#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <functional>
#include <iostream>

namespace gamelib
{
	class HttpClient
	{
	public:
		using StreamCallback = std::function<bool(std::string_view)>;

		// Post content (body) to a url; wait for the response
		static std::string Post(const std::string& url, const std::string& body);

		// Post content (body to a url; receive chunks asynchronously via callbacks
		static void PostWithStreamingCallback(const std::string& url, const std::string& body, StreamCallback onChunk);

		// Get content from a url
		static std::string Get(const std::string& url);
	};
}

#endif