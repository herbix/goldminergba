#include "vram_manager.h"

//==================================================
// VramScreenBlock
//==================================================

VramScreenBlock::VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 width, const u8 height)
    : base_ptr(base_ptr), 
    sbb_id(base_ptr != nullptr ? ((u32)base_ptr - MEM_VRAM) / SBB_SIZE : 0),
    sbb_size(size / SBB_SIZE), size_def(size_def), affine(affine), width(width), height(height),
    manager(mgr), size(size) {
}

VramScreenBlock::~VramScreenBlock() {
    manager.deallocate_screen_block(this, base_ptr, size);
}

void VramScreenBlock::clear() {
    dma3_fill(base_ptr, 0, size);
}

void VramScreenBlock::clear(s16 x, s16 y, u16 w, u16 h) {
    clamp_rect(x, y, w, h, width, height);
    for (u16 row = 0; row < h; row++) {
        u16 index = (y + row) * width + x;
        u16 count = w;
        if (index % 2 != 0) {
            // odd index, clear first entry
            ((SCR_ENTRY*)base_ptr)[index] = 0;
            index++;
            count--;
        }
        SCR_ENTRY *row_ptr = &((SCR_ENTRY*)base_ptr)[index];
        row_ptr[count - 1] = 0; // dma3 fill is per 32-bit. If count is odd, the last entry won't be cleared.
        dma3_fill(row_ptr, 0, count * sizeof(SCR_ENTRY));
    }
}

//==================================================
// VramScreenBlockRegular
//==================================================

VramScreenBlockRegular::RowAccessor::RowAccessor(VramScreenBlockRegular &block, const u16 y)
    : block(block), y(y % 32), sbb_base((block.width / 32) * (y / 32)) {}

VramScreenBlockRegular::VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height)
    : VramScreenBlock(mgr, base_ptr, size, size_def, false, width, height) {
}

void VramScreenBlockRegular::put_surface(VramSurface &surface, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h) {
    clamp_rect(sx, sy, w, h, surface.tile_width, surface.tile_height);
    for (u16 y = 0; y < h; y++) {
        RowAccessor row = (*this)[dy + y];
        u16 tile_base = surface.base_index + (sy + y) * surface.tile_width + sx;
        for (u16 x = 0; x < w; x++) {
            row[dx + x] = (tile_base + x) | SE_PALBANK(palette_index);
        }
    }
}

void VramScreenBlockRegular::put_tilemap(VramSurface &tileset, TileMapData &tilemap, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h) {
    clamp_rect(sx, sy, w, h, tilemap.data.width, tilemap.data.height);
    for (u16 y = 0; y < h; y++) {
        RowAccessor row = (*this)[dy + y];
        const u16 *tilemap_row = &tilemap.data.data[(sy + y) * tilemap.data.width + sx];
        for (u16 x = 0; x < w; x++) {
            row[dx + x] = (tilemap_row[x] + tileset.base_index) | SE_PALBANK(palette_index);
        }
    }
}

//==================================================
// VramScreenBlockAffine
//==================================================

VramScreenBlockAffine::VramScreenBlockAffine(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height)
    : VramScreenBlock(mgr, base_ptr, size, size_def, true, width, height) {
}
