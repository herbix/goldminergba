#include "game.h"
#include "shop.h"
#include "infra/vram_manager.h"
#include <cstdlib>

extern ShopScene shop_scene;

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

GameScene::GameScene() : Scene(), top_panel(scene), mine_field(scene), player(scene, timer_set, mine_field), timer_set(scene) {
    add(&top_panel);
    add(&player);
    add(&mine_field);
    add(&timer_set);
}

void GameScene::enter() {
	std::srand(REG_VCOUNT + random_counter);

    game_state.money_target = get_money_target_for_level(game_state.level);
    game_state.time = 60 * 60; // reset time to 1 minute
    exiting_game = false;

    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();

    vram_control.set_mode(DCNT_MODE0);

    blend_controller.blend_black(BLD_ALL, 16);
    timer_set.fade_in_black(10);

    Scene::enter();

    vram_control.set_obj_mapping_mode(DCNT_OBJ_1D);
    vram_control.set_obj_visible(true);
}

void GameScene::draw() {
    Scene::draw();
}

void GameScene::update() {
    key_poll();
    Scene::update();

    if (exiting_game) {
        return;
    }

    if (game_state.time > 0) {
        game_state.time--;
    }
    if ((game_state.time == 0 || key_hit(KEY_A)) && player.get_state() != Player::COLLECT) {
        exiting_game = true;
        timer_set.fade_out_black(10, [this]() {
            set_next_scene(shop_scene);
        });
    }
}

void GameScene::exit() {
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}