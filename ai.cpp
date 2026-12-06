#include "ai.h"
#include "map.h"

Perception updatePerception(const Enemy&, const GameState&) {
    // STUB(A)：尚未接入距离、视线或隐身；默认不感知玩家。
    return {};
}

void updateMemory(Enemy&, int) {
    // TODO(A)：记录新情报及 8 回合过期规则，不得修改位置、血量。
}

Action makeDecision(Enemy& enemy, const GameState&) {
    // STUB(A)：四类敌人当前均等待，尚无 FSM/效用函数。
    return {ActionType::Wait, enemy.pos};
}

void shareInformation(std::vector<Enemy>&, int) {
    // TODO(A)：明确范围与频率；转发旧情报不能刷新其原始时间。
}
