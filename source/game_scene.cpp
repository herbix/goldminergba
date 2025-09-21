#include "game_scene.h"
#include "game_state.h"
#include "info_scene.h"
#include "infra/vram_manager.h"
#include "infra/audio.h"
#include "sound_hover_bin.h"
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

    exiting_game_scene = false;
    paused = false;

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
    if (!exiting_game_scene) {
        if (key_hit(KEY_START)) {
            paused = !paused;
            direct_sound_player.play(SoundData(sound_hover_bin, sound_hover_bin_size));
            if (paused) {
                blend_controller.blend_black(BLD_ALL, 8);
            } else {
                blend_controller.blend_off();
            }
        }

        if (paused) {
            if (key_hit(KEY_A)) {
                paused = false;
                exit_level();
            }
#ifdef DEBUG
            if (key_hit(KEY_B)) {
                paused = false;
                exiting_game_scene = true;
                timer_set.fade_out_black(10, [this]() {
                    game_state.next_level();
                    set_next_scene(*this);
                });
            }
#endif
            return;
        }
    }

    Scene::update();

    if (exiting_game_scene) {
        return;
    }

    if (game_state.time > 0) {
        game_state.time--;
    }
    if (game_state.time == 0 && player.get_state() != Player::COLLECT) {
        exit_level();
    }
}

void GameScene::exit() {
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}

void GameScene::exit_level() {
    exiting_game_scene = true;
    timer_set.fade_out_black(10, [this]() {
        if (game_state.money >= game_state.money_target) {
            info_scene.mode = InfoScene::SUCCESS;
            game_state.enter_shop();
        } else {
            info_scene.mode = InfoScene::FAIL;
            save_state.max_money = std::max(save_state.max_money, game_state.money);
            save_state.max_level = std::max(save_state.max_level, game_state.level);
            save_state.save();
        }
        set_next_scene(info_scene);
    });
}