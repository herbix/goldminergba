#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "infra/vram_screen_block.h"
#include "infra/blend.h"
#include "infra/audio.h"
#include "info_scene.h"
#include "common.h"
#include "info_bg_png_bin.h"
#include "info_board_tiles_png_bin.h"
#include "info_board_bin.h"
#include "info_board_text_png_bin.h"
#include "font_info_board_png_bin.h"
#include "sound_start_bin.h"
#include "sound_win_bin.h"
#include "sound_hit_bad_bin.h"
#include "game_scene.h"
#include "game_state.h"
#include "shop.h"

extern GameScene game_scene;
extern ShopScene shop_scene;

InfoScene::InfoScene() : Scene(), info_bg(1), board_bg(2), timer_set(scene) {
    add(&timer_set);
}

void InfoScene::enter() {
    vram_control.set_mode(DCNT_MODE1);
    blend_controller.blend_black(BLD_ALL, 16);
    timer_set.fade_in_black(10);
    
    TileSetData info_bg_tileset(info_bg_png_bin);
    VramSurface &info_bg_surface = vram_manager.allocate_surface(0, 30, 20, true);
    info_bg_surface.draw_tile_set(info_bg_tileset);

    VramScreenBlockRegular &info_bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    info_bg_screen_block.clear(0, 0, info_bg_screen_block.tile_width, info_bg_screen_block.tile_height);
    info_bg_screen_block.put_surface(info_bg_surface, PALETTE_INFO_BG, 0, 0, 0, 0, info_bg_surface.tile_width, info_bg_surface.tile_height);

    info_bg.set_offset(0, 0);
    info_bg.set_screen_block(info_bg_screen_block, info_bg_surface, 3);
    info_bg.set_visible(true);

    TileSetData board_tileset(info_board_tiles_png_bin);
    VramSurface &board_surface = vram_manager.allocate_surface(2, board_tileset.data.tile_num, 1, true);
    board_surface.draw_tile_set(board_tileset);
    VramSurface8Bpp &board_surface8bpp = static_cast<VramSurface8Bpp&>(board_surface);

    VramScreenBlockAffine &board_screen_block = vram_manager.allocate_screen_block_affine(BG_AFF_32x32);
    board_screen_block.fill(0, 0, board_screen_block.tile_width, board_screen_block.tile_height, board_surface.base_index);
    TileMapData board_tilemap(info_board_bin);
    board_screen_block.put_tilemap(board_surface8bpp, board_tilemap, 0, 0, 0, 0, board_tilemap.data.width, board_tilemap.data.height);

    board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
    board_bg.set_screen_block(board_screen_block, board_surface8bpp, 2);
    board_bg.set_visible(true);

    VramSurface8Bpp &text_surface = static_cast<VramSurface8Bpp&>(vram_manager.allocate_surface(2, 17, 7, true));
    text_surface.fill(0, 0, text_surface.tile_width * VramSurface::TILE_SIZE, text_surface.tile_height * VramSurface::TILE_SIZE, 182);
    board_screen_block.put_surface(text_surface, 0, 0, 1, 1, text_surface.tile_width, text_surface.tile_height);
    ImageData info_board_text(info_board_text_png_bin);
    text_surface.draw_image(info_board_text, 0, mode * 16, 4, 6, info_board_text.data.width, 16, true);

    switch (mode) {
        case START_GAME: {
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "$%d", game_state.money_target);
            text_surface.draw_text(FontData(font_info_board_png_bin), buffer, 4, 27, 184, true);
            direct_sound_player.play(SoundData(sound_start_bin, sound_start_bin_size));
            break;
        }
        case SUCCESS: {
            direct_sound_player.play(SoundData(sound_win_bin, sound_win_bin_size));
            Matrix22 board_matrix;
            board_matrix.scale(0.01f, 0.01f);
            board_bg.set_affine(board_matrix);
            board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));

            timer_set.add_timer(30, [this](u16 d, u16 md) {
                Fixed progress = Fixed(md - d) / md;
                Fixed scale = progress * 1.2f;
                Matrix22 board_matrix;
                board_matrix.scale(scale, scale);
                board_bg.set_affine(board_matrix);
                board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
            }).then(10, [this](u16 d, u16 md) {
                Fixed progress = Fixed(md - d) / md;
                Fixed scale = 1.2f - progress * 0.2f;
                Matrix22 board_matrix;
                board_matrix.scale(scale, scale);
                board_bg.set_affine(board_matrix);
                board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
            }, [this]() {
                Matrix22 board_matrix;
                board_bg.set_affine(board_matrix);
                board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
            });
            break;
        }
        case FAIL: {
            direct_sound_player.play(SoundData(sound_hit_bad_bin, sound_hit_bad_bin_size));
            timer_set.add_timer(40, [this](u16 d, u16 md) {
                Fixed progress = Fixed(d) / md;
                board_bg.set_offset(Vector2(120, -72 * progress + 80 * (1 - progress)), Vector2(76, 36));
            }, [this]() {
                board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
            });
            break;
        }
    }

    timer_set.add_timer(120, nullptr, [this]() {
        timer_set.fade_out_black(10, [this]() {
            switch(mode) {
                case START_GAME:
                    Scene::set_next_scene(game_scene);
                    break;
                case SUCCESS:
                    Scene::set_next_scene(shop_scene);
                    break;
                case FAIL:
                    //Scene::set_next_scene(title_scene);
                    break;
            };
        });
    });

    Scene::enter();
}

void InfoScene::exit() {
    info_bg.set_visible(false);
    board_bg.set_visible(false);
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}

void InfoScene::draw() {
    /*
    Matrix22 board_matrix;
    board_matrix.rotate(board_rotation);
    board_bg.set_affine(board_matrix);
    board_bg.set_offset(Vector2(120, 80), Vector2(76, 36));
*/
    Scene::draw();
}