#include "game.h"
#include "infra/vram_manager.h"

struct game_state game_state = {
    .money = 0,
    .money_target = 100,
    .level = 1,
    .time = 60 * 60,
    .num_bomb = 0,
};

GameScene::GameScene() : Scene(), top_panel(*this), mine_field(*this), player(*this, mine_field), fade_controller(*this) {
    add(&top_panel);
    add(&player);
    add(&mine_field);
    add(&fade_controller);
}

void GameScene::enter() {
    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();

    VramControl::set_mode(DCNT_MODE0);
    Sprite::keep_vram_sprites = true;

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

    game_state.time--;
    if (game_state.time == 0) {
        game_state.level++;
        game_state.time = 60 * 60; // reset time to 1 minute
        set_next_scene(*this);
    }
}

void GameScene::exit() {
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}