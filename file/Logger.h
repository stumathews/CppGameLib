#pragma once
#include <iostream>
#include <functional>
#include <memory>

#include "TextFile.h"

namespace gamelib
{
	class TextFile;
	typedef std::function<void(std::string)> LoggingFunc;

	class Logger
	{			
	public:
		/// <summary>
		/// Create Logger
		/// </summary>
		static Logger* Get();
		Logger(const Logger& other) = delete;
		Logger& operator=(const Logger& other) = delete;
		~Logger();

		/// <summary>
		/// Log message to logger
		/// </summary>
		/// <param name="message">Message to log</param>
		/// <param name="show">if true, log the message otherwise do nothing</param>
		/// <param name="logStdout">Log to std out</param>
		void LogThis(const std::string& message, bool show = true, bool logStdout = true) const;
	protected:
		static Logger* instance;
	private:
		LoggingFunc func;	
		void static LogToStdOut(const std::string& message);
		explicit Logger(LoggingFunc func = nullptr);
		std::shared_ptr<TextFile> logfile {};
	};
}
