#include "game.h"
#include "infra/vram_manager.h"
#include "bg1_png_bin.h"
#include "bg2_png_bin.h"
#include "bg3_png_bin.h"
#include "bg4_png_bin.h"
#include "item_anim_bin.h"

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

MineField::MineField(const Scene &scene)
    : Container(scene) {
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

    Container::enter();

    Item *item;
    add(item = create_item(ITEM_BAG));
    item->set_center_position(100, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(60, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(120, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(140, 60);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(20, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(160, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(180, 60);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(200, 100);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(100, 140);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(120, 140);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(140, 140);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(160, 140);
    add(item = create_item(ITEM_BAG));
    item->set_center_position(180, 140);

    Pig *pig;
    add(pig = create_pig(false));
    pig->set_center_position(200, 120);
    pig->set_move(true, 80);
    add(pig = create_pig(true));
    pig->set_center_position(60, 80);
    pig->set_move(false, 120);
}

void MineField::exit() {
    field_bg.set_visible(false);
    for (Object *obj : objects) {
        delete obj;
    }
    objects.clear();
    item_surfaces.clear();
    Container::exit();
}

Item *MineField::get_intersecting_item(CollisionZone &zone) {
    for (Object *obj : objects) {
        Item *item = static_cast<Item*>(obj);
        if (item->get_collision_zone().intersects(zone)) {
            return item;
        }
    }
    return nullptr;
}

std::vector<Item*> MineField::get_intersecting_items(CollisionZone &zone) {
    std::vector<Item*> items;
    for (Object *obj : objects) {
        Item *item = static_cast<Item*>(obj);
        if (item->get_collision_zone().intersects(zone)) {
            items.push_back(item);
        }
    }
    return items;
}

void MineField::draw() {
    Container::draw();
}

void MineField::update() {
    Container::update();
}

static struct Item::item_info item_infos[] = {
    // weight,        price,  w,  h,  x,  y, palette,       shape
    { ITEM_WEIGHT(5.00),  20, 13, 10,  0,  0, PALETTE_ITEM1, Item::RECTANGLE }, // Rock small
    { ITEM_WEIGHT(10.0),  11, 17, 14, -1, -1, PALETTE_ITEM1, Item::RECTANGLE }, // Rock big
    { ITEM_WEIGHT(10.0), 500, 25, 25, -1,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold25
    { ITEM_WEIGHT(5.00), 250, 21, 21,  0,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold20
    { ITEM_WEIGHT(3.30), 100, 14, 14,  0,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold14
    { ITEM_WEIGHT(1.43),  50,  8,  7,  0,  0, PALETTE_ITEM1, Item::RECTANGLE }, // Gold8
    { ITEM_WEIGHT(1.00),   1, 13, 13,  0, -2, PALETTE_ITEM2, Item::CIRCLE }, // Bag
    { ITEM_WEIGHT(1.25),  20, 12, 12,  0,  0, PALETTE_ITEM2, Item::CIRCLE }, // Skull
    { ITEM_WEIGHT(1.43),   7, 11,  7,  0, -1, PALETTE_ITEM2, Item::RECTANGLE }, // Bone
    { ITEM_WEIGHT(0.90),   1, 15, 16,  0, -1, PALETTE_ITEM2, Item::RECTANGLE }, // TNT
    { ITEM_WEIGHT(1.25), 600,  9,  8,  0,  0, PALETTE_ITEM3, Item::CIRCLE }, // Diamond
    { ITEM_WEIGHT(0.90),   2, 12,  9, -1, -1, PALETTE_ITEM3, Item::RECTANGLE }, // Pig
    { ITEM_WEIGHT(0.90), 602, 12,  9, -1, -1, PALETTE_ITEM3, Item::RECTANGLE }, // Pig with diamond
};

Item* MineField::create_item(u8 item_type) {
    if (item_type == ITEM_TNT) {
        return new TNT(scene, item_infos[item_type], *item_surfaces[item_type], *item_surfaces[ITEM_IMG_TNT_REMAINING]);
    }

    if (item_type == ITEM_BAG) {
        return new Bag(scene, item_infos[item_type], *item_surfaces[item_type]);
    }

    if (item_type >= item_surfaces.size()) {
        return nullptr;
    }

    Item::item_info &info = item_infos[item_type];
    return new Item(scene, info, *item_surfaces[item_type]);
}

Pig* MineField::create_pig(bool has_diamond) {
    Item::item_info &info = item_infos[has_diamond ? ITEM_PIG_DIAMOND : ITEM_PIG];
    return new Pig(scene, info, has_diamond);
}
