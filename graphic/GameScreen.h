#ifndef CPPGAMELIB_GAMESCREEN_H
#define CPPGAMELIB_GAMESCREEN_H
#include <string>

namespace gamelib
{
    struct GameScreen
    {
        int Width = 800;
        int Height = 600;
        const std::string Title = "My Game Title Goes Here";
        bool Hide = false;
    };
}

#endif
