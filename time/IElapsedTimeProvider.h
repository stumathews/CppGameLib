#pragma once

namespace gamelib
{
	class IElapsedTimeProvider  // NOLINT(cppcoreguidelines-special-member-functions)
	{
	public:
		virtual ~IElapsedTimeProvider() = default;
		virtual unsigned long GetElapsedTimeInMs() = 0;
		virtual float  GetElapsedTimeInSecs() = 0;
	};
}