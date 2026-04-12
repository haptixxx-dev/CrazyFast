#include <crazyfast/core/engine.h>

#include "game.h"

int main(int argc, char* argv[]) {
    cf::Engine engine("CrazyFast Runner", 1280, 720);
    RunnerGame game;
    engine.run(game);
    return 0;
}
