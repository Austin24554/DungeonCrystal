#include "game.h"
#include "ui.h"

int main() {
    initUI();
    GameState game = createGame();
    while (game.result == GameResult::Running) {
        renderGame(game);
        Command command = readCommand();
        updateGame(game, command);
    }
    renderGame(game);
    showGameResult(game.result);
    closeUI();
    return 0;
}
