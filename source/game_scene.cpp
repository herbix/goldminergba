#include "game.h"
#include "infra/vram_manager.h"
#include <cstdlib>

static const u32 money_targets[] = {
    0, 650, 1195, 2010, 3095, 4450, 6075, 7970, 10135, 12570, 15275,
};

static u32 get_money_target_for_level(u16 level) {
    if (level <= 10) {
        return money_targets[level];
    }
    return 15275 + (level - 10) * 2705;
}

struct game_state game_state = {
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

GameScene::GameScene() : Scene(), top_panel(*this), mine_field(*this), player(*this, mine_field), fade_controller(*this) {
    add(&top_panel);
    add(&player);
    add(&mine_field);
    add(&fade_controller);
}

void GameScene::enter() {
	std::srand(REG_VCOUNT + random_counter);

    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();

    VramControl::set_mode(DCNT_MODE0);

    fade_controller.fade_in(10);

    Scene::enter();

    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    VramControl::set_obj_visible(true);
}

void GameScene::draw() {
    Scene::draw();
}

void GameScene::update() {
    key_poll();
    Scene::update();

    if (game_state.time > 0) {
        game_state.time--;
    }
    if ((game_state.time == 0 || key_hit(KEY_A)) && player.get_state() != Player::COLLECT) {
        game_state.level++;
        game_state.money_target = get_money_target_for_level(game_state.level);
        game_state.time = 60 * 60; // reset time to 1 minute
        game_state.strength = false;
        set_next_scene(*this);
    }
}

void GameScene::exit() {
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}