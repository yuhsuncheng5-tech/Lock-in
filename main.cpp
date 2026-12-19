// Application entry point.

#include "Game.h"
#include <cstdlib>
#include <ctime>

// Seed randomness and run the game. Return -1 if initialization fails, otherwise 0.
int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    Game game;
    if (!game.init()) return -1;
    game.run();
    return 0;
}
