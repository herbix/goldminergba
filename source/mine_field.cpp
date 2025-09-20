#include "game_scene.h"
#include "infra/vram_manager.h"
#include "bg1_png_bin.h"
#include "bg2_png_bin.h"
#include "bg3_png_bin.h"
#include "bg4_png_bin.h"
#include "item_anim_bin.h"
#include "pig_png_bin.h"
#include "game_state.h"

struct bg_tileset_data {
    TileSetData tile_set;
    u8 palette;
};

static struct bg_tileset_data get_bg_image_data(u16 level) {
    switch (((level - 1) / 2) % 4) {
        default:
        case 0:
            return { TileSetData(bg1_png_bin), PALETTE_BG_1 };
        case 1:
            return { TileSetData(bg2_png_bin), PALETTE_BG_2 };
        case 2:
            return { TileSetData(bg3_png_bin), PALETTE_BG_3 };
        case 3:
            return { TileSetData(bg4_png_bin), PALETTE_BG_4 };
    }
}

MineField::MineField(Scene &scene)
    : Container(scene), field_bg(3) {
}

void MineField::enter() {
    struct bg_tileset_data bg_data = get_bg_image_data(game_state.level);
    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_tile_set(bg_data.tile_set);

    VramScreenBlockRegular &bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    bg_screen_block.clear();
    bg_screen_block.put_surface(bg_surface, bg_data.palette, 0, 0, 0, 0, 30, 18);

    field_bg.set_offset(0, -16);
    field_bg.set_screen_block(bg_screen_block, bg_surface, 3);
    field_bg.set_visible(true);

    AnimData item_img_data(item_anim_bin);
    for (u16 i = 0; i < item_img_data.data.layer_num; i++) {
        auto img_frame = item_img_data.get_img_frame(i, 0);
        struct sprite_size_info ssi = get_sprite_size_info(img_frame.width, img_frame.height);
        VramSurface &item_surface = vram_manager.allocate_surface(CHAR_BLOCK_OBJ, ssi.tile_width, ssi.tile_height);
        item_surface.clear();
        item_surface.draw_image(item_img_data.img_data, img_frame.x, img_frame.y, 0, 0, img_frame.width, img_frame.height);
        item_surfaces.push_back(&item_surface);
    }

    AnimDataV2 pig_anim_data(pig_png_bin);
    for (u16 i = 0; i < pig_anim_data.data.img_num; i++) {
        auto img_frame = pig_anim_data.img_frames[i];
        VramSurface &pig_surface = vram_manager.allocate_surface(CHAR_BLOCK_OBJ, img_frame.tile_width, img_frame.tile_height);
        pig_surface.clear();
        pig_surface.draw_tile_set(pig_anim_data.tile_set_data, img_frame.tile_index, 0, 0, img_frame.tile_width, img_frame.tile_height);
        pig_anim_surfaces.push_back(&pig_surface);
    }

    Container::enter();
    generate_level(game_state.level);
}

void MineField::exit() {
    field_bg.set_visible(false);
    for (Object *obj : objects) {
        delete obj;
    }
    objects.clear();
    for (VramSurface *surface : item_surfaces) {
        delete surface;
    }
    item_surfaces.clear();
    for (VramSurface *surface : pig_anim_surfaces) {
        delete surface;
    }
    pig_anim_surfaces.clear();
    Container::exit();
}

Item *MineField::get_intersecting_item(const CollisionZone &zone) {
    for (Object *obj : objects) {
        Item *item = static_cast<Item*>(obj);
        if (item->get_collision_zone().intersects(zone)) {
            return item;
        }
    }
    return nullptr;
}

std::vector<Item*> MineField::get_intersecting_items(const CollisionZone &zone) {
    std::vector<Item*> items;
    for (Object *obj : objects) {
        Item *item = static_cast<Item*>(obj);
        if (item->get_collision_zone().intersects(zone)) {
            items.push_back(item);
        }
    }
    return items;
}

bool MineField::intersects_any_item(const CollisionZone &zone) {
    for (Object *obj : objects) {
        Item *item = static_cast<Item*>(obj);
        if (item->get_collision_zone().intersects(zone)) {
            return true;
        }
    }
    return false;
}

void MineField::draw() {
    Container::draw();
}

void MineField::update() {
    Container::update();
}
