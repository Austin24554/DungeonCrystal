#include "game.h"
#include "ui.h"
#include <random>

int main() {
    initUI();
    std::mt19937 seeds(std::random_device{}());
    while (true) {
        GameState game = createRandomGame(seeds());
        while (game.result == GameResult::Running) {
            renderGame(game);
            Command command = readCommand();
            if (command == Command::NewMap) {
                game = createRandomGame(seeds());
                continue;
            }
            updateGame(game, command);
        }
        renderGame(game);
        if (showGameResult(game.result) != Command::NewMap) break;
    }
    closeUI();
    return 0;
}
