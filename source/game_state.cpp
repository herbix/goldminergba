#include "game_state.h"

static const u32 money_targets[] = {
    0, 650, 1195, 2010, 3095, 4450, 6075, 7970, 10135, 12570, 15275,
};

static u32 get_money_target_for_level(u16 level) {
    if (level <= 10) {
        return money_targets[level];
    }
    return 15275 + (level - 10) * 2705;
}

GameState game_state = {
    .money = 0,
    .money_target = get_money_target_for_level(1),
    .level = 1,
    .time = 60 * 60,
    .num_dynamite = 0,
    .strength = false,
    .strength_tonic = false,
    .lucky_clover = false,
    .rock_collector_book = false,
    .bone_collector_book = false,
    .diamond_polish = false,
};

void GameState::reset() {
    money = 0;
    money_target = get_money_target_for_level(1);
    level = 1;
    time = 60 * 60; // 1 minute
    num_dynamite = 0;
    strength = false;
    strength_tonic = false;
    lucky_clover = false;
    rock_collector_book = false;
    bone_collector_book = false;
    diamond_polish = false;
}

void GameState::next_level() {
    level++;
    money_target = get_money_target_for_level(level);
    time = 60 * 60; // reset time to 1 minute
    strength = false;
}

void GameState::enter_shop() {
    strength_tonic = false;
    lucky_clover = false;
    rock_collector_book = false;
    bone_collector_book = false;
    diamond_polish = false;
}
