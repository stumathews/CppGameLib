#include <gmock/gmock.h>
#include "structure/GameStructure.h"
#include "structure/IGameLoopStrategy.h"
#include "objects/GameWorldData.h"
#include "graphic/GameScreen.h"

using namespace gamelib;

class MockGameLoopStrategy : public gamelib::IGameLoopStrategy
{
public:
    MOCK_METHOD(void, Update, (const gamelib::DeltaTime* deltaTime), (override));
    MOCK_METHOD(void, Draw, (), (override));
    MOCK_METHOD(void, Loop, (gamelib::GameWorldData* gameWorldData), (override));
};

TEST(GameStructureTests, DoLoopUsesUnderlyingGameLoopStrategy)
{
    GameWorldData gameworldData;
    const auto mockGameLoopStrategy = std::make_shared<MockGameLoopStrategy>();

    // Set up the mock
    EXPECT_CALL(*mockGameLoopStrategy, Loop(&gameworldData)).Times(1);

    GameStructure gameStructure(std::dynamic_pointer_cast<IGameLoopStrategy>(mockGameLoopStrategy));

    // Initialize the game structure before calling DoGameLoop
    const bool initSuccess = gameStructure.Initialize({
        .Width = 800,
        .Height = 600,
        .Title = "Test",
        .Hide = true },"Resources.xml","conf");

    EXPECT_TRUE(initSuccess);

    // Call it
    EXPECT_TRUE(gameStructure.DoGameLoop(&gameworldData));
}

TEST(GameStructureTests, MustCallInitialize) {
    GameWorldData gameworldData;
    const auto mockGameLoopStrategy = std::make_shared<MockGameLoopStrategy>();

    // Set up the mock
    EXPECT_CALL(*mockGameLoopStrategy, Loop(&gameworldData)).Times(0);

    const GameStructure gameStructure(std::dynamic_pointer_cast<IGameLoopStrategy>(mockGameLoopStrategy));

    // Call it, but forget to call initialize should result in a false result
    EXPECT_FALSE(gameStructure.DoGameLoop(&gameworldData));
}