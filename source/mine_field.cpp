#include "game.h"
#include "infra/vram_manager.h"
#include "bg1_png_bin.h"
#include "bg2_png_bin.h"
#include "bg3_png_bin.h"
#include "bg4_png_bin.h"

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

    Container::enter();
}

void MineField::exit() {
    field_bg.set_visible(false);
}

void MineField::draw() {
    Container::draw();
}

void MineField::update() {
    Container::update();
}
