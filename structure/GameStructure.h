#pragma once

#include <functional>
#include <memory>

#include "FixedStepGameLoop.h"
#include "events/EventSubscriber.h"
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
		static bool Initialize(int screenWidth, int screenHeight, const std::string &windowTitle,
		                       const std::string &resourceFilePath, const std::string &sceneFolderPath,
		                       bool hideWindow );

		// Releases resources incl. resource admin and other game subsystems
		static bool Unload();

		~GameStructure();

		// Do the Game Loop
		bool DoGameLoop(GameWorldData* gameWorldData) const;	
		

	private:
		// Initialize SDL
		static bool InitializeSdl(int screenWidth, int screenHeight, const std::string &windowTitle, bool hideWindow, bool verbose);

		// Reference to the provided game loop
		std::shared_ptr<IGameLoopStrategy> gameLoop;
	};
}
