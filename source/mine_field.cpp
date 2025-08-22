#include "game.h"
#include "infra/vram_manager.h"
#include "bg1_png_bin.h"
#include "bg2_png_bin.h"
#include "bg3_png_bin.h"
#include "bg4_png_bin.h"
#include "item_anim_bin.h"

struct bg_image_data {
    ImageData image;
    u8 palette;
};

static struct bg_image_data get_bg_image_data(u16 level) {
    switch (((level - 1) / 2) % 4) {
        default:
        case 0:
            return { ImageData(bg1_png_bin), PALETTE_BG_1 };
        case 1:
            return { ImageData(bg2_png_bin), PALETTE_BG_2 };
        case 2:
            return { ImageData(bg3_png_bin), PALETTE_BG_3 };
        case 3:
            return { ImageData(bg4_png_bin), PALETTE_BG_4 };
    }
}

MineField::MineField(const Scene &scene)
    : Container(scene) {
}

void MineField::enter() {
    struct bg_image_data bg_data = get_bg_image_data(game_state.level);
    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_image(bg_data.image, 0, 0, 0, 0, bg_data.image.data.width, bg_data.image.data.height);

    VramScreenBlockRegular &bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    bg_screen_block.clear();
    bg_screen_block.put_surface(bg_surface, bg_data.palette, 0, 0, 0, 0, 30, 18);

    field_bg.set_offset(0, -16);
    field_bg.set_screen_block(bg_screen_block, bg_surface, 3);
    field_bg.set_visible(true);

    AnimData item_img_data(item_anim_bin);
    for (u16 i = 0; i < MAX_ITEMS; i++) {
        auto img_frame = item_img_data.get_img_frame(i, 0);
        struct sprite_size_info ssi = get_sprite_size_info(img_frame.width, img_frame.height);
        VramSurface &item_surface = vram_manager.allocate_surface(CHAR_BLOCK_OBJ, ssi.tile_width, ssi.tile_height);
        item_surface.clear();
        item_surface.draw_image(item_img_data.img_data, img_frame.x, img_frame.y, 0, 0, img_frame.width, img_frame.height);
        item_surfaces.push_back(&item_surface);
    }

    Container::enter();

    Item *item;
    add(item = create_item(ITEM_ROCK_2));
    item->set_position(100, 100);
    add(item = create_item(ITEM_ROCK_2));
    item->set_position(60, 100);
    add(item = create_item(ITEM_ROCK_1));
    item->set_position(120, 100);
    add(item = create_item(ITEM_GOLD_25));
    item->set_position(140, 60);
    add(item = create_item(ITEM_GOLD_20));
    item->set_position(160, 100);
    add(item = create_item(ITEM_GOLD_14));
    item->set_position(180, 60);
    add(item = create_item(ITEM_GOLD_8));
    item->set_position(200, 100);
    add(item = create_item(ITEM_BAG));
    item->set_position(100, 140);
    add(item = create_item(ITEM_SKULL));
    item->set_position(120, 140);
    add(item = create_item(ITEM_BONE));
    item->set_position(140, 140);
    add(item = create_item(ITEM_TNT));
    item->set_position(160, 140);
    add(item = create_item(ITEM_DIAMOND));
    item->set_position(180, 140);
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

void MineField::draw() {
    Container::draw();
}

void MineField::update() {
    Container::update();
}

struct item_info {
    FIXED weight;
    u16 price;
    u16 width;
    u16 height;
    s8 sprite_x_offset;
    s8 sprite_y_offset;
    u8 palette;
    u8 shape;
};

static struct item_info item_infos[MAX_ITEMS] = {
    { float2fx(2),  20, 13, 10,  0,  0, PALETTE_ITEM1, Item::RECTANGLE }, // Rock small
    { float2fx(2),  11, 17, 14, -1, -1, PALETTE_ITEM1, Item::RECTANGLE }, // Rock big
    { float2fx(2), 500, 25, 25, -1,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold25
    { float2fx(2), 250, 21, 21,  0,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold20
    { float2fx(2), 100, 14, 14,  0,  1, PALETTE_ITEM1, Item::CIRCLE }, // Gold14
    { float2fx(2),  80,  8,  7,  0,  0, PALETTE_ITEM1, Item::RECTANGLE }, // Gold8
    { float2fx(2),   1, 13, 13,  0, -2, PALETTE_ITEM2, Item::CIRCLE }, // Bag
    { float2fx(2),  20, 12, 12,  0,  0, PALETTE_ITEM2, Item::CIRCLE }, // Skull
    { float2fx(2),   7, 11,  7,  0, -1, PALETTE_ITEM2, Item::RECTANGLE }, // Bone
    { float2fx(2),   1, 15, 16,  0, -1, PALETTE_ITEM2, Item::RECTANGLE }, // TNT
    { float2fx(2), 600,  9,  8,  0,  0, PALETTE_ITEM3, Item::CIRCLE }, // Diamond
};

Item* MineField::create_item(u8 item_type) {
    if (item_type >= item_surfaces.size()) {
        return nullptr;
    }

    item_info &info = item_infos[item_type];
    Item *item;
    if (info.shape == Item::RECTANGLE) {
        item = new Item(scene, item_type, info.price, info.weight, info.width, info.height, info.sprite_x_offset, info.sprite_y_offset);
    } else {
        item = new Item(scene, item_type, info.price, info.weight, info.width, info.sprite_x_offset, info.sprite_y_offset);
    }
    item->set_image(*item_surfaces[item_type], info.palette);
    return item;
}
