#include "Game.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    Game::Game game;
    if (!game.init()) {
        return 1;
    }

    game.run();
    return 0;
}