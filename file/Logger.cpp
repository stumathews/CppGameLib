#include "Logger.h"
#include "Logging/ErrorLogManager.h"
using namespace std;

namespace gamelib
{
	Logger::Logger(LoggingFunc func) : func(std::move(func))
	{
		logfile = std::make_shared<TextFile>("gamelib.log");
	}

	Logger* Logger::Get()
	{
		if (instance == nullptr)
		{
			instance = new Logger( [=](const std::string& message)
			{
				LogToStdOut(message);
			});
		}
		return instance;
	}

	Logger* Logger::instance = nullptr;

	Logger::~Logger()
	{
		logfile->Close();
	}

	void Logger::LogThis(const string& message, const bool beVerbose, const bool logStdout) const
	{
		bool fallbackToStdOut = func == nullptr;

		// Verbose logging goes to specific function, writes to file usually
		if (beVerbose)
		{
			if (!fallbackToStdOut)
			{
				fallbackToStdOut = true;

				// use logging function
				func(message);
			}
			else
			{
				// Fallback to std output
				LogToStdOut(message);
			}

			logfile->Append(message + "\n");
		}

		// Explicitly asked to write to std out
		if (logStdout && !fallbackToStdOut)
		{
			LogToStdOut(message);
		}
	}

	void Logger::LogToStdOut(const string& message)
	{
		cout << message << "\n";
	}

}
