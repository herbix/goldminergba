#include <cstdlib>
#include <cstdio>
#include "shop.h"
#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "infra/audio.h"
#include "shoptiles_png_bin.h"
#include "shopbg_bin.h"
#include "shopkeeper_bin.h"
#include "shopitem_png_bin.h"
#include "font_png_bin.h"
#include "cursor_png_bin.h"
#include "shop_help_png_bin.h"
#include "shop_desc_png_bin.h"
#include "sound_hover_bin.h"
#include "sound_ding_bin.h"
#include "sound_hit_bad_bin.h"

ShopScene::ShopScene()
    : Scene(), shop_bg(3), keeper_and_text(2), shop_item_set(scene), fade_controller(scene), timer_set(scene), cursor(nullptr) {
    add(&shop_item_set);
    add(&fade_controller);
    add(&timer_set);
}

void ShopScene::enter() {
	std::srand(REG_VCOUNT + random_counter);

    VramControl::set_mode(DCNT_MODE0);
    fade_controller.fade_in(10);

    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();
    
    TileSetData shoptiles(shoptiles_png_bin);
    shop_bg_surface = &vram_manager.allocate_surface(0, shoptiles.data.tile_num, 1);
    shop_bg_surface->draw_tile_set(shoptiles);
    
    TileMapData shop_bg_tiles(shopbg_bin);
    VramScreenBlockRegular &shop_bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    shop_bg_screen_block.clear();
    shop_bg_screen_block.put_tilemap(*shop_bg_surface, shop_bg_tiles, PALETTE_SHOP, 0, 0, 0, 0, shop_bg_tiles.data.width, shop_bg_tiles.data.height);
    shop_bg.set_offset(0, 0);
    shop_bg.set_screen_block(shop_bg_screen_block, *shop_bg_surface, 3);
    shop_bg.set_visible(true);

    TileMapData keeper(shopkeeper_bin);
    VramScreenBlockRegular &keeper_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    item_desc_surface = &vram_manager.allocate_surface(0, 26, 4);
    item_desc_surface->clear();
    help_text_surface = &vram_manager.allocate_surface(0, 21, 4);
    help_text_surface->clear();
    keeper_screen_block.clear();
    keeper_screen_block.put_tilemap(*shop_bg_surface, keeper, PALETTE_SHOP, 0, 0, 20, 6, keeper.data.width, keeper.data.height);
    keeper_screen_block.put_surface(*item_desc_surface, PALETTE_SHOP_DESC, 0, 0, 2, 16, item_desc_surface->tile_width, item_desc_surface->tile_height);
    keeper_screen_block.put_surface(*help_text_surface, PALETTE_SHOP_DESC, 0, 0, 1, 4, help_text_surface->tile_width, help_text_surface->tile_height);
    keeper_and_text.set_offset(0, 0);
    keeper_and_text.set_screen_block(keeper_screen_block, *shop_bg_surface, 3);
    keeper_and_text.set_visible(true);

    Scene::enter();

    money_display = game_state.money;
    money_sprite = new SpriteRegular(*this, 64, 32, PALETTE_TEXT);
    FontData font(font_png_bin);
    char buffer[16];
    sprintf(buffer, "$%u", money_display);
    money_sprite->get_surface().clear(0, 0, 64, 32);
    money_sprite->get_surface().draw_text(font, buffer, 0, 0, FONT_COLOR_GREEN);
    money_sprite->set_position(35, 11);
    money_sprite->set_priority(3);
    money_sprite->set_visible(true);
    add(money_sprite);

    ShopItem *item = shop_item_set[0];
    TileSetData cursor_tiles(cursor_png_bin);
    cursor = new SpriteRegular(*this, 16, 16, PALETTE_ITEM1);
    cursor->set_image_tile_set(cursor_tiles, 0, 2, 2);
    cursor->set_position(item->get_center_x() - 3,  item->get_center_y());
    cursor->set_priority(3);
    cursor->set_visible(true);
    add(cursor);

    timer_set.add_timer(52, [this](u16 d, u16 md) {
        if (d % 2 == 1) {
            return;
        }
        ImageData help_text_img(shop_help_png_bin);
        u16 progress = (md - d - 1) / 2;
        u16 x = 3 + 12 * (progress % 13);
        u16 y = 3 + 13 * (progress / 13);
        help_text_surface->draw_image(help_text_img, x, y, x, y, 12, 13);
        if (d % 14 == 0) {
            direct_sound_player.play(SoundData(sound_hover_bin, sound_hover_bin_size));
        }
    });

    display_desc_timer = show_cursor_item_desc();

    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    VramControl::set_obj_visible(true);
}

void ShopScene::exit() {
    shop_bg.set_visible(false);
    keeper_and_text.set_visible(false);

    delete shop_bg_surface;
    delete item_desc_surface;
    delete help_text_surface;
    shop_bg_surface = nullptr;
    item_desc_surface = nullptr;
    help_text_surface = nullptr;
    remove_delete_setnull(cursor);
    remove_delete_setnull(money_sprite);
    display_desc_timer = nullptr;

    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}

void ShopScene::draw() {
    u32 old_money_display = money_display;
    money_display = lerp_d4(money_display, game_state.money);
    if (money_display != old_money_display) {
        char buffer[16];
        FontData font(font_png_bin);
        sprintf(buffer, "$%u", money_display);
        money_sprite->get_surface().clear(0, 0, 64, 14);
        money_sprite->get_surface().draw_text(font, buffer, 0, 0, FONT_COLOR_GREEN);
    }

    Scene::draw();
}

void ShopScene::update() {
    key_poll();
    Scene::update();

    u8 old_cursor_index = cursor_index;
    bool has_bought = false;
    if (key_hit(KEY_LEFT)) {
        if (cursor_index > 0) {
            cursor_index--;
        }
    } else if (key_hit(KEY_RIGHT)) {
        if (cursor_index + 1 < shop_item_set.size()) {
            cursor_index++;
        }
    } else if (key_hit(KEY_A) && cursor_index < shop_item_set.size()) {
        ShopItem *item = shop_item_set[cursor_index];
        if (game_state.money >= item->get_price()) {
            game_state.money -= item->get_price();
            switch (item->item_type) {
                case SHOP_ITEM_DYNAMITE:
                    game_state.num_dynamite++;
                    break;
                case SHOP_ITEM_STRENGTH_TONIC:
                    game_state.strength = true;
                    game_state.strength_tonic = true;
                    break;
                case SHOP_ITEM_LUCKY_CLOVER:
                    game_state.lucky_clover = true;
                    break;
                case SHOP_ITEM_ROCK_BOOK:
                    game_state.rock_collector_book = true;
                    break;
                case SHOP_ITEM_BONE_BOOK:
                    game_state.bone_collector_book = true;
                    break;
                case SHOP_ITEM_DIAMOND_POLISH:
                    game_state.diamond_polish = true;
                    break;
            }
            shop_item_set.remove_delete(item);
            if (shop_item_set.size() == 0) {
                cursor->set_visible(false);
            } else {
                if (cursor_index >= shop_item_set.size()) {
                    cursor_index = shop_item_set.size() - 1;
                }
            }
            direct_sound_player.play(SoundData(sound_ding_bin, sound_ding_bin_size));
            has_bought = true;
        } else {
            direct_sound_player.play(SoundData(sound_hit_bad_bin, sound_hit_bad_bin_size));
        }
    }

    if (cursor_index < shop_item_set.size()) {
        ShopItem *item = shop_item_set[cursor_index];
        s16 target_x = item->get_center_x() - 3;
        cursor->set_position(lerp_d4(cursor->get_x(), target_x),  cursor->get_y());
    }

    if (old_cursor_index != cursor_index || has_bought) {
        if (display_desc_timer != nullptr) {
            timer_set.remove_timer(*display_desc_timer);
            display_desc_timer = nullptr;
        }
        display_desc_timer = show_cursor_item_desc();
    }
}

TimerSet::Timer* ShopScene::show_cursor_item_desc() {
    item_desc_surface->clear();
    if (cursor_index >= shop_item_set.size()) {
        return nullptr;
    }

    u8 item_type = shop_item_set[cursor_index]->item_type;
    return &timer_set.add_timer(34 * 2, [this, item_type](u16 d, u16 md) {
        if (d % 2 == 1) {
            return;
        }
        ImageData desc_text_img(shop_desc_png_bin);
        u16 progress = (md - d - 1) / 2;
        u16 x = 2 + 12 * (progress % 17);
        u16 y = 2 + 13 * (progress / 17);
        item_desc_surface->draw_image(desc_text_img, x, y + item_type * 32, x, y, 12, 13);
    });
}

ShopItemSet::ShopItemSet(const Scene &scene)
    : Container(scene) {
}

void ShopItemSet::enter() {
    AnimDataV2 shop_item_anim_data(shopitem_png_bin);
    for (u16 i = 0; i < shop_item_anim_data.data.img_num; i++) {
        auto img_frame = shop_item_anim_data.get_img_frame(i, 0);
        VramSurface &shop_item_surface = vram_manager.allocate_surface(CHAR_BLOCK_OBJ, img_frame.tile_width, img_frame.tile_height);
        shop_item_surface.clear();
        shop_item_surface.draw_tile_set(shop_item_anim_data.tile_set_data, img_frame.tile_index, 0, 0, img_frame.tile_width, img_frame.tile_height);
        shop_item_surfaces.push_back(&shop_item_surface);
    }

    Container::enter();

    while (objects.size() == 0) {
        generate_shop_items();
    }
}

void ShopItemSet::exit() {
    for (Object *obj : objects) {
        delete obj;
    }
    objects.clear();
    for (VramSurface *surface : shop_item_surfaces) {
        delete surface;
    }
    shop_item_surfaces.clear();
    Container::exit();
}

void ShopItemSet::generate_shop_items() {
    u16 x = 10;
    if (game_state.num_dynamite < 5) {
        add(new ShopItem(scene, SHOP_ITEM_DYNAMITE, *shop_item_surfaces[SHOP_ITEM_DYNAMITE], x));
        x += 30;
    }
    if (rand() % 5 < 2) {
        add(new ShopItem(scene, SHOP_ITEM_STRENGTH_TONIC, *shop_item_surfaces[SHOP_ITEM_STRENGTH_TONIC], x));
        x += 30;
    }
    if (rand() % 5 < 2) {
        add(new ShopItem(scene, SHOP_ITEM_LUCKY_CLOVER, *shop_item_surfaces[SHOP_ITEM_LUCKY_CLOVER], x));
        x += 30;
    }
    if (rand() % 5 < 3) {
        add(new ShopItem(scene, SHOP_ITEM_ROCK_BOOK, *shop_item_surfaces[SHOP_ITEM_ROCK_BOOK], x));
        x += 30;
    }
    if (rand() % 5 < 3) {
        add(new ShopItem(scene, SHOP_ITEM_BONE_BOOK, *shop_item_surfaces[SHOP_ITEM_BONE_BOOK], x));
        x += 30;
    }
    if (rand() % 2 < 1) {
        if (objects.size() == 5) {
            x -= 30;
            remove_delete(objects.back());
        }
        add(new ShopItem(scene, SHOP_ITEM_DIAMOND_POLISH, *shop_item_surfaces[SHOP_ITEM_DIAMOND_POLISH], x));
        x += 30;
    }
}

static u8 shop_item_palette[] = {
    PALETTE_ITEM2, PALETTE_ITEM2, PALETTE_ITEM3,
    PALETTE_ITEM3, PALETTE_ITEM1, PALETTE_ITEM2,
};

ShopItem::ShopItem(const Scene &scene, u8 item_type, VramSurface &surface, u16 x)
    : Object(scene), sprite(scene, surface, shop_item_palette[item_type]), price_sprite(scene, 32, 16, PALETTE_TEXT), price(0), item_type(item_type) {
    sprite.set_position(x, 80);
    sprite.set_priority(3);
    sprite.set_visible(true);

    switch (item_type) {
        case SHOP_ITEM_DYNAMITE:
            price = (std::rand() % 300 + 1) + game_state.level * 2;
            break;
        case SHOP_ITEM_STRENGTH_TONIC:
            price = (std::rand() % 300 + 100);
            break;
        case SHOP_ITEM_LUCKY_CLOVER:
            price = (std::rand() % (game_state.level * 50) + 1) + game_state.level * 2;
            break;
        case SHOP_ITEM_ROCK_BOOK:
            price = (std::rand() % 150 + 1);
            break;
        case SHOP_ITEM_BONE_BOOK:
            price = (std::rand() % 150 + 1);
            break;
        case SHOP_ITEM_DIAMOND_POLISH:
            price = (std::rand() % (game_state.level * 100) + 1) + 200;
            break;
        default:
            price = 0;
            break;
    }
    char price_str[10];
    std::sprintf(price_str, "$%d", price);
    FontData font_data(font_png_bin);
    u16 text_width = price_sprite.get_surface().draw_text(font_data, price_str, 0, 0, FONT_COLOR_GREEN);
    price_sprite.set_position(x + (32 - text_width) / 2, 114);
    price_sprite.set_priority(3);
    price_sprite.set_visible(true);
}

void ShopItem::draw() {
    sprite.draw();
    price_sprite.draw();
}

void ShopItem::update() {
    sprite.update();
    price_sprite.update();
}
