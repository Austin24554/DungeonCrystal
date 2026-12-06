#include "ui.h"
#include "map.h"

#include <iostream>

namespace {
char tileSymbol(const GameState& game, Point pos) {
    if (!isInside(game.map, pos)) return '?';
    if (game.player.pos == pos) return 'P';
    for (const auto& enemy : game.enemies) {
        if (enemy.hp <= 0 || enemy.pos != pos) continue;
        switch (enemy.type) {
        case EnemyType::Hunter: return 'H';
        case EnemyType::Guardian: return 'G';
        case EnemyType::Ambusher: return 'A';
        case EnemyType::Fleeing: return 'R';
        }
    }
    for (const auto& item : game.items) {
        if (item.collected || item.pos != pos) continue;
        switch (item.type) {
        case ItemType::Crystal: return '*';
        case ItemType::Heal: return '+';
        case ItemType::Speed: return 'S';
        case ItemType::Invisibility: return 'I';
        }
    }
    switch (game.map.tiles[pos.y][pos.x]) {
    case Tile::Wall: return '#';
    case Tile::Floor: return '.';
    case Tile::Exit: return 'E';
    }
    return '?';
}
}

void initUI() {
    std::cout << "DungeonCrystal - foundation v0.1\n"
              << "WASD move | F attack (TODO) | Space wait | Q quit\n"
              << "Type ONE key then Enter; empty/invalid line does nothing.\n"
              << "Legend: # wall . floor P player H/G/A/R enemy * crystal E exit\n"
              << "Items: + heal S speed I invisibility (effects TODO)\n"
              << "AI/pathfinding/combat/collection/victory are NOT implemented.\n";
}

void renderGame(const GameState& game) {
    std::cout << "\nHP: " << game.player.hp << '/' << game.player.maxHp
              << " | Crystals: " << game.player.crystals << '/' << REQUIRED_CRYSTALS
              << " | Turn: " << game.turn << '\n';
    // 先校验形状；不因损坏或非矩形数据访问越界。
    if (!isInside(game.map, {0, 0})) {
        std::cout << "[invalid map]\n";
        return;
    }
    for (int y = 0; y < game.map.height; ++y) {
        for (int x = 0; x < game.map.width; ++x)
            std::cout << tileSymbol(game, {x, y});
        std::cout << '\n';
    }
    const std::size_t begin = game.logs.size() > 3 ? game.logs.size() - 3 : 0;
    for (std::size_t i = begin; i < game.logs.size(); ++i)
        std::cout << "> " << game.logs[i] << '\n';
}

Command readCommand() {
    std::cout << "Command> " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) return Command::Quit;
    // 兼容重定向的 CRLF；保留空格，不能用 >> char 吃掉等待键。
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() != 1) return Command::None;
    switch (line[0]) {
    case 'w': case 'W': return Command::Up;
    case 's': case 'S': return Command::Down;
    case 'a': case 'A': return Command::Left;
    case 'd': case 'D': return Command::Right;
    case 'f': case 'F': return Command::Attack;
    case ' ': return Command::Wait;
    case 'q': case 'Q': return Command::Quit;
    default: return Command::None;
    }
}

void showGameResult(GameResult result) {
    switch (result) {
    case GameResult::Running: std::cout << "Game is running.\n"; break;
    case GameResult::Won: std::cout << "You won!\n"; break;
    case GameResult::Lost: std::cout << "You lost.\n"; break;
    case GameResult::Quit: std::cout << "Game ended: Quit.\n"; break;
    }
}

void closeUI() {
    std::cout << "Goodbye.\n";
}
