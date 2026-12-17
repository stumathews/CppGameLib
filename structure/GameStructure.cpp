#include <net/Networking.h>
#include <iostream>
#include "GameStructure.h"
#include <functional>
#include "audio/AudioManager.h"
#include "common/Common.h"
#include "events/EventManager.h"
#include "graphic/SDLGraphicsManager.h"
#include "resource/ResourceManager.h"
#include "scene/SceneManager.h"
#include <string>
#include <net/NetworkManager.h>
#include "Logging/ErrorLogManager.h"
#include "font/FontManager.h"
#include "file/SettingsManager.h"
#include <time/time.h>

#ifdef CPPGAMELIB_HAS_HTTP
#include "curl/curl.h"
#endif

using namespace std;

namespace gamelib
{
	GameStructure::GameStructure(std::shared_ptr<IGameLoopStrategy> gameLoop): gameLoop(std::move(gameLoop))
	{
	}

	bool GameStructure::Initialize(int screenWidth,
	                               int screenHeight,
	                               const string& windowTitle,
	                               const string& resourceFilePath,
	                               const string& sceneFolderPath,
	                               const bool hideWindow = false)
	{
		if (isInitialized)
		{
			return true;
		}

		// Read config about the game's settings
		const auto verbose = SettingsManager::Bool("global", "verbose");


		LogMessage("Initializing GameStructure...", verbose);

		// If 0 provided, it means read from the config file
		if (screenWidth == 0) { screenWidth = SettingsManager::Int("global", "screen_width"); }
		if (screenHeight == 0) { screenHeight = SettingsManager::Int("global", "screen_height"); }

		// Perform the initialization
		if (SettingsManager::Bool("global", "isNetworkGame"))
		{
			LogMessage("Initializing NetworkManager...", verbose);
			LogOnFailure(NetworkManager::Get()->Initialize(), "Could not initialize network manager");
		}

		const auto title = SettingsManager::Bool("global", "isNetworkGame")
							   ? NetworkManager::Get()->IsGameServer()
									 ? windowTitle + " (Multi-player - Server)"
									 : windowTitle + " (Multi-player - Client)"
							   : windowTitle + " - Single Player Mode";

#ifdef CPPGAMELIB_HAS_HTTP
		// Initialize Curl
		LogMessage("Initializing curl", verbose, false);
		if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
			throw std::runtime_error("CURL initialization failed");
#endif

		// Final check to see if all subsystems are initialized OK
		if (IsFailedOrFalse(LogOnFailure(InitializeSdl(screenWidth, screenHeight, title, hideWindow, verbose), "Could not initialize SDL, aborting.")) ||
			IsFailedOrFalse(LogOnFailure(EventManager::Get()->Initialize(), "Could not initialize event manager")) ||
			IsFailedOrFalse(LogOnFailure(ResourceManager::Get()->Initialize(resourceFilePath), "Could not initialize resource manager")) ||
			IsFailedOrFalse(LogOnFailure(SceneManager::Get()->Initialize(sceneFolderPath), "Could not initialize scene manager")))
		{
			LogMessage("One or more subsystems failed to initialize", verbose, true);
			return false;
		}

		isInitialized = true;

		return isInitialized;
	}

	bool GameStructure::Unload()
	{
		try
		{
			// Unload all the content currently stored in memory
			ResourceManager::Get()->Unload();

			// Finish/Finalize library usage

			FontManager::Unload();
			SdlGraphicsManager::Unload();

			SDL_Quit();

#ifdef CPPGAMELIB_HAS_HTTP
		curl_global_cleanup();
#endif

			// All was well
			return true;
		}
		catch (exception& e)
		{
			// Something went wrong
			ErrorLogManager::GetErrorLogManager()->LogMessage(e.what());
			return false;
		}
	}

	GameStructure::~GameStructure()
	{
		// Ensure we unload when this object is about to die/destruct
		Unload();
	}

	bool GameStructure::DoGameLoop(GameWorldData* gameWorldData) const
	{
		if (!isInitialized)
		{
			LogMessage("GameStructure not Initialized.Call GameStructure::Initialize before calling DoGameLoop()", true, true);
			return false;
		}

		// Run the game loop, using the loop's update and draw functions
		gameLoop->Loop(gameWorldData);

		std::cout << "Game done" << '\n';

		return true;
	}

	bool GameStructure::InitializeSdl(const int screenWidth, const int screenHeight, const string& windowTitle, const bool hideWindow = false, const bool verbose = false)
	{
		LogMessage("Initializing SDL...", verbose);
		// Initialize SDL Video and Audio subsystems
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0)
		{
			std::stringstream message;
			message << "SDL could not initialize:" << SDL_GetError();

			Logger::Get()->LogThis(message.str());

			return false;
		}

		// Initialize Graphics, Audio and Font subsystems
		const auto graphicsSystemInitialized = SdlGraphicsManager::Get()->Initialize(screenWidth, screenHeight, windowTitle.c_str(), hideWindow);
		const auto audioSystemInitialized = AudioManager::Initialize();
		const auto fontSystemInitialized = FontManager::Initialize();

		const auto allSystemsInitialized = graphicsSystemInitialized || audioSystemInitialized || fontSystemInitialized;

		return LogOnFailure(allSystemsInitialized, "Failed to initialize SDL graphics manager");
	}
}
