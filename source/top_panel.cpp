#include "game.h"
#include "infra/vram_manager.h"
#include "toppaneltiles_png_bin.h"
#include "toppanel_bin.h"
#include "font_png_bin.h"
#include "item_anim_bin.h"

TopPanel::TopPanel(const Scene &scene, struct game_state &game_state)
    : Container(scene), game_state(game_state), font(font_png_bin) {
}

void TopPanel::enter() {
    ImageData toppaneltiles(toppaneltiles_png_bin);

    VramSurface &toppaneltiles_surface = vram_manager.allocate_surface(0, toppaneltiles.data.width / 8, toppaneltiles.data.height / 8);
    toppaneltiles_surface.draw_image(toppaneltiles, 0, 0, 0, 0, toppaneltiles.data.width, toppaneltiles.data.height);

    TileMapData toppanel_tiles(toppanel_bin);
    VramScreenBlockRegular &toppanel_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    toppanel_screen_block.clear();
    toppanel_screen_block.put_tilemap(toppaneltiles_surface, toppanel_tiles, PALETTE_TOP_PANEL, 0, 0, 0, 0, toppanel_tiles.data.width, toppanel_tiles.data.height);

    panel.set_offset(0, 1);
    panel.set_screen_block(toppanel_screen_block, toppaneltiles_surface, 3);
    panel.set_visible(true);
    
    Container::enter();

    add(money_sprite = new Sprite(scene, 64, 32, PALETTE_ITEM3));
    money_sprite->set_position(30, 4);
    money_sprite->set_priority(3);
    money_sprite->get_surface().clear();
    money_sprite->set_visible(true);
    
    add(level_time_sprite = new Sprite(scene, 32, 32, PALETTE_ITEM3));
    level_time_sprite->set_position(219, 4);
    level_time_sprite->set_priority(3);
    money_sprite->get_surface().clear();
    level_time_sprite->set_visible(true);

    add(bomb_sprite = new Sprite(scene, 32, 16, PALETTE_ITEM2));
    bomb_sprite->set_position(155, 19);
    bomb_sprite->set_priority(3);
    bomb_sprite->get_surface().clear();
    bomb_sprite->set_visible(true);

    current_money = -1;
    current_money_target = -1;
    current_level = -1;
    current_time = -1;
    current_num_bomb = -1;
}

static inline void delete_sprite(TopPanel &top_panel, Sprite *&sprite) {
    if (sprite != nullptr) {
        top_panel.remove(sprite);
        delete sprite;
        sprite = nullptr;
    }
}
        

void TopPanel::exit() {
    panel.set_visible(false);

    delete_sprite(*this, money_sprite);
    delete_sprite(*this, level_time_sprite);
    delete_sprite(*this, bomb_sprite);

    Container::exit();
}

void TopPanel::draw() {
    char buffer[16];

    if (current_money != game_state.money) {
        current_money = game_state.money;
        sprintf(buffer, "$%u", current_money);
        money_sprite->get_surface().clear(0, 0, 64, 14);
        money_sprite->get_surface().draw_font(font, buffer, 0, 0, 10);
    }

    if (current_money_target != game_state.money_target) {
        current_money_target = game_state.money_target;
        sprintf(buffer, "$%u", current_money_target);
        money_sprite->get_surface().clear(0, 14, 64, 14);
        money_sprite->get_surface().draw_font(font, buffer, 0, 14, 9);
    }

    if (current_time != (game_state.time / 60)) {
        current_time = game_state.time / 60;
        sprintf(buffer, "%u", current_time);
        level_time_sprite->get_surface().clear(0, 0, 32, 14);
        level_time_sprite->get_surface().draw_font(font, buffer, 0, 0, 9);
    }

    if (current_level != game_state.level) {
        current_level = game_state.level;
        sprintf(buffer, "%u", current_level);
        level_time_sprite->get_surface().clear(0, 14, 32, 14);
        level_time_sprite->get_surface().draw_font(font, buffer, 0, 14, 9);
    }

    if (current_num_bomb != game_state.num_bomb) {
        current_num_bomb = game_state.num_bomb;
        bomb_sprite->get_surface().clear();
        AnimData item(item_anim_bin);
        const AnimData::anim_img_frame_data &img = item.get_img_frame(ITEM_BOMB, 0);
        if (current_num_bomb <= 5) {
            for (u16 i = 0; i < current_num_bomb; i++) {
                bomb_sprite->get_surface().draw_image(item.img_data, img.x, img.y, i * img.width, 0, img.width, img.height);
            }
        } else {
            bomb_sprite->get_surface().draw_image(item.img_data, img.x, img.y, 0, 0, img.width, img.height);
            sprintf(buffer, "*%u", current_num_bomb);
            bomb_sprite->get_surface().draw_font(font, buffer, img.width + 1, 1, 5);
        }
    }

    Container::draw();
}

void TopPanel::update() {
    Container::update();
}
