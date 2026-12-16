#include "Game.h"
#include <cstdlib>
#include <ctime>

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    Game game;
    if (!game.init()) return -1;
    game.run();
    return 0;
}
