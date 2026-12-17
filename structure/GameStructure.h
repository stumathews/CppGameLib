#pragma once

#include <functional>
#include <memory>

#include "FixedStepGameLoop.h"
#include "events/EventSubscriber.h"
#include "graphic/GameScreen.h"
#include "time/DeltaTime.h"

namespace gamelib
{
	class IGameLoopStrategy;
	class VariableGameLoop;
	class GameWorldData;

	/// <summary>
	/// logical structure of the game such as the game initialization, game loop etc.
	/// </summary>
	class GameStructure final
	{
	public:

		GameStructure(const GameStructure& other) = delete;
		GameStructure(const GameStructure&& other) = delete;
		GameStructure& operator=(const GameStructure& other) = delete;
		GameStructure& operator=(const GameStructure&& other) = delete;

		// Pass in your game-loop strategy (this will contain your loop and the update and draw functions your loop will call)
		explicit GameStructure(std::shared_ptr<IGameLoopStrategy> gameLoop);

		// Initialize all dependencies and requirements (eg. SDL, EventManager, ResourceManager,SceneManager)
		bool Initialize(int screenWidth, int screenHeight, const std::string &windowTitle,
		                       const std::string &resourceFilePath, const std::string &sceneFolderPath,
		                       bool hideWindow );

		// Same as Initialize(...) but less typing
		bool Initialize(const GameScreen &gameScreen, const std::string &resourceFilePath, const std::string &sceneFolderPath) {
			return Initialize(gameScreen.Width, gameScreen.Height, gameScreen.Title, resourceFilePath, sceneFolderPath, gameScreen.hide);
		}

		// Run your game loop, using the loop's update and draw functions
		bool DoGameLoop(GameWorldData* gameWorldData) const;	

		// Releases resources incl. resource admin and other game subsystems
		static bool Unload();

		~GameStructure();

	private:
		// Initialize SDL
		static bool InitializeSdl(int screenWidth, int screenHeight, const std::string &windowTitle, bool hideWindow, bool verbose);

		// Reference to the provided game loop
		std::shared_ptr<IGameLoopStrategy> gameLoop;
		bool isInitialized = false;
	};
}
