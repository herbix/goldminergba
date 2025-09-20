#include "game_scene.h"
#include "game_state.h"
#include "info_scene.h"
#include "infra/vram_manager.h"
#include "infra/audio.h"
#include "sound_ding_bin.h"
#include <cstdlib>

extern InfoScene info_scene;

GameScene::GameScene() : Scene(), top_panel(scene), mine_field(scene), player(scene, timer_set, mine_field), timer_set(scene) {
    add(&top_panel);
    add(&player);
    add(&mine_field);
    add(&timer_set);
}

void GameScene::enter() {
	std::srand(REG_VCOUNT + random_counter);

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
    if (key_hit(KEY_START)) {
        paused = !paused;
        direct_sound_player.play(SoundData(sound_ding_bin, sound_ding_bin_size));
        if (paused) {
            blend_controller.blend_black(BLD_ALL, 8);
        } else {
            blend_controller.blend_off();
        }
    }

    if (paused) {
        return;
    }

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
            if (game_state.money >= game_state.money_target) {
                info_scene.mode = InfoScene::SUCCESS;
                game_state.enter_shop();
            } else {
                info_scene.mode = InfoScene::FAIL;
            }
            set_next_scene(info_scene);
        });
    }
}

void GameScene::exit() {
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}