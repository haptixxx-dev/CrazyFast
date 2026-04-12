#include "game.h"

#if defined(CRAZYFAST_GAME_SHARED)

extern "C" {

cf::Game* crazyfast_game_create() {
    return new RunnerGame();
}

void crazyfast_game_destroy(cf::Game* game) {
    delete game;
}

const char* crazyfast_game_api_version() {
    return "1";
}

} // extern "C"

#endif
