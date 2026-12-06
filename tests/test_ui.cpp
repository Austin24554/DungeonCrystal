#include "ui.h"
#include "game.h"

#include <iostream>
#include <sstream>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "FAIL line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    return 1; } } while (false)

namespace {
// 临时替换标准流，析构时恢复：测试不需要真人输入，也不改公共接口。
struct Streams {
    std::istringstream input;
    std::ostringstream output;
    std::streambuf* oldInput;
    std::streambuf* oldOutput;
    explicit Streams(const std::string& text) : input(text),
        oldInput(std::cin.rdbuf(input.rdbuf())), oldOutput(std::cout.rdbuf(output.rdbuf())) {}
    ~Streams() {
        std::cin.rdbuf(oldInput);
        std::cout.rdbuf(oldOutput);
        std::cin.clear();
    }
};
}

int main() {
    {
        Streams streams("w\nW\ns\nS\na\nA\nd\nD\nf\nF\n \nq\nQ\n\n?\nww\n.\n  \nw\r\n");
        for (Command expected : {Command::Up, Command::Up, Command::Down, Command::Down,
                                  Command::Left, Command::Left, Command::Right, Command::Right,
                                  Command::Attack, Command::Attack, Command::Wait,
                                  Command::Quit, Command::Quit, Command::None,
                                  Command::None, Command::None, Command::None,
                                  Command::None, Command::Up}) CHECK(readCommand() == expected);
        CHECK(readCommand() == Command::Quit); // EOF 安全退出。
    }
    {
        Streams streams("d"); // 文件末尾没有换行仍处理最后一个指令。
        CHECK(readCommand() == Command::Right);
        CHECK(readCommand() == Command::Quit);
    }
    {
        Streams streams("");
        GameState game = createGame();
        const auto tilesBefore = game.map.tiles;
        const auto logsBefore = game.logs;
        const Point playerBefore = game.player.pos;
        initUI();
        renderGame(game);
        showGameResult(GameResult::Running);
        showGameResult(GameResult::Won);
        showGameResult(GameResult::Lost);
        showGameResult(GameResult::Quit);
        closeUI();
        const std::string text = streams.output.str();
        for (const std::string token : {"WASD", "Space wait", "HP: 100/100",
                                       "Crystals: 0/3", "Turn: 0", "won", "lost", "Quit", "Goodbye"})
            CHECK(text.find(token) != std::string::npos);
        // 分割出实际地图行检查实体，而非只在图例中找到字符就算显示通过。
        std::istringstream lines(text);
        std::string line;
        int rows = 0, player = 0, enemy = 0, crystal = 0, exit = 0;
        while (std::getline(lines, line)) {
            if (line.size() != 30 || line.front() != '#') continue;
            ++rows;
            for (char symbol : line) {
                player += symbol == 'P'; enemy += symbol == 'H';
                crystal += symbol == '*'; exit += symbol == 'E';
            }
        }
        CHECK(rows == 20 && player == 1 && enemy == 1 && crystal == 3 && exit == 1);
        CHECK(game.map.tiles == tilesBefore && game.player.pos == playerBefore);
        CHECK(game.logs == logsBefore && game.player.hp == 100 && game.turn == 0);
        CHECK(game.items.size() == 3 && !game.items.front().collected);
        CHECK(game.enemies.front().pos == Point{6, 3} && game.enemies.front().hp == 100);
        game.map.tiles[0].clear();
        renderGame(game);
        CHECK(streams.output.str().find("[invalid map]") != std::string::npos);
    }
    std::cout << "PASS UI input/EOF/text/map checks (window/debug UI pending).\n";
}
