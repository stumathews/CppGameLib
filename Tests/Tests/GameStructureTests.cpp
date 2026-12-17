#include <gmock/gmock.h>
#include "structure/GameStructure.h"
#include "structure/IGameLoopStrategy.h"
#include "objects/GameWorldData.h"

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

    // Setup the mock
    EXPECT_CALL(*mockGameLoopStrategy, Loop(&gameworldData)).Times(1);

    const GameStructure gameStructure(std::dynamic_pointer_cast<IGameLoopStrategy>(mockGameLoopStrategy));
    EXPECT_TRUE(gameStructure.DoGameLoop(&gameworldData));
}