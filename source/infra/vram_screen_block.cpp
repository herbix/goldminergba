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
    CpuFastSet(0, base_ptr, (size / 4) | CS_CPY32);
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
