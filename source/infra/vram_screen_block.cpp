#include "vram_manager.h"

//==================================================
// VramScreenBlock
//==================================================

VramScreenBlock::VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 tile_width, const u8 tile_height)
    : base_ptr(base_ptr), 
    sbb_id(base_ptr != nullptr ? ((u32)base_ptr - MEM_VRAM) / SBB_SIZE : 0),
    sbb_size(size / SBB_SIZE), size_def(size_def), affine(affine), tile_width(tile_width), tile_height(tile_height),
    manager(mgr), size(size) {
}

VramScreenBlock::~VramScreenBlock() {
    manager.deallocate_screen_block(this, base_ptr, size);
}

void VramScreenBlock::clear() {
    dma3_fill(base_ptr, 0, size);
}

//==================================================
// VramScreenBlockRegular
//==================================================

VramScreenBlockRegular::VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height)
    : VramScreenBlock(mgr, base_ptr, size, size_def, false, width, height) {
}

void VramScreenBlockRegular::clear(s16 x, s16 y, u16 w, u16 h) {
    clamp_rect(x, y, w, h, tile_width, tile_height);
    if (x < 32 && x + w > 32) {
        clear(x, y, 32 - x, h);
        clear(32, y, x + w - 32, h);
        return;
    }
    u16 sbb = (tile_width / 32) * (y / 32) + (x / 32);
    u16 row_start_index = sbb * 32 + (y % 32);
    x = x % 32;
    for (u16 row = 0; row < h; row++) {
        u16 index = (row_start_index + row) * 32 + x;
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

void VramScreenBlockRegular::fill(s16 x, s16 y, u16 w, u16 h, SCR_ENTRY entry) {
    clamp_rect(x, y, w, h, tile_width, tile_height);
    if (x < 32 && x + w > 32) {
        fill(x, y, 32 - x, h, entry);
        fill(32, y, x + w - 32, h, entry);
        return;
    }
    u16 sbb = (tile_width / 32) * (y / 32) + (x / 32);
    u16 row_start_index = sbb * 32 + (y % 32);
    x = x % 32;
    for (u16 row = 0; row < h; row++) {
        u16 index = (row_start_index + row) * 32 + x;
        u16 count = w;
        if (index % 2 != 0) {
            // odd index, fill first entry
            ((SCR_ENTRY*)base_ptr)[index] = entry;
            index++;
            count--;
        }
        SCR_ENTRY *row_ptr = &((SCR_ENTRY*)base_ptr)[index];
        row_ptr[count - 1] = entry; // dma3 fill is per 32-bit. If count is odd, the last entry won't be filled.
        dma3_fill(row_ptr, entry | (entry << (8 * sizeof(SCR_ENTRY))), count * sizeof(SCR_ENTRY));
    }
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

void VramScreenBlockAffine::clear(s16 x, s16 y, u16 w, u16 h) {
    clamp_rect(x, y, w, h, tile_width, tile_height);
    for (u16 row = 0; row < h; row++) {
        u16 index = (y + row) * tile_width + x;
        u16 aligned_x_start = (index + 3) / 4 * 4;
        u16 aligned_x_end = (index + w) / 4 * 4;
        SCR_AFF_ENTRY *row_ptr = &((SCR_AFF_ENTRY*)base_ptr)[index];
        if (aligned_x_start >= aligned_x_end) {
            for (u16 i = 0; i < w; i++) {
                row_ptr[i] = 0;
            }
        } else {
            row_ptr[0] = 0;
            row_ptr[1] = 0;
            row_ptr[2] = 0;
            row_ptr[w - 1] = 0;
            row_ptr[w - 2] = 0;
            row_ptr[w - 3] = 0;
            dma3_fill(&((SCR_AFF_ENTRY*)base_ptr)[aligned_x_start], 0, (aligned_x_end - aligned_x_start) * sizeof(SCR_AFF_ENTRY));
        }
    }
}

void VramScreenBlockAffine::fill(s16 x, s16 y, u16 w, u16 h, SCR_AFF_ENTRY entry) {
    clamp_rect(x, y, w, h, tile_width, tile_height);
    u32 copied_entry = entry | (entry << 16);
    copied_entry = copied_entry | (copied_entry << 8);
    for (u16 row = 0; row < h; row++) {
        u16 index = (y + row) * tile_width + x;
        u16 aligned_x_start = (index + 3) / 4 * 4;
        u16 aligned_x_end = (index + w) / 4 * 4;
        SCR_AFF_ENTRY *row_ptr = &((SCR_AFF_ENTRY*)base_ptr)[index];
        if (aligned_x_start >= aligned_x_end) {
            for (u16 i = 0; i < w; i++) {
                row_ptr[i] = entry;
            }
        } else {
            row_ptr[0] = entry;
            row_ptr[1] = entry;
            row_ptr[2] = entry;
            row_ptr[w - 1] = entry;
            row_ptr[w - 2] = entry;
            row_ptr[w - 3] = entry;
            dma3_fill(&((SCR_AFF_ENTRY*)base_ptr)[aligned_x_start], copied_entry, (aligned_x_end - aligned_x_start) * sizeof(SCR_AFF_ENTRY));
        }
    }
}

void VramScreenBlockAffine::put_surface(VramSurface8Bpp &surface, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h) {
    clamp_rect(sx, sy, w, h, surface.tile_width, surface.tile_height);
    for (u16 y = 0; y < h; y++) {
        RowAccessor row = (*this)[dy + y];
        u16 tile_base = surface.base_index + (sy + y) * surface.tile_width + sx;
        for (u16 x = 0; x < w; x++) {
            row[dx + x] = (tile_base + x) & 0xFF;
        }
    }
}

void VramScreenBlockAffine::put_tilemap(VramSurface8Bpp &tileset, TileMapData &tilemap, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h) {
    clamp_rect(sx, sy, w, h, tilemap.data.width, tilemap.data.height);
    for (u16 y = 0; y < h; y++) {
        RowAccessor row = (*this)[dy + y];
        const u16 *tilemap_row = &tilemap.data.data[(sy + y) * tilemap.data.width + sx];
        for (u16 x = 0; x < w; x++) {
            row[dx + x] = (tilemap_row[x] + tileset.base_index) & 0xFF;
        }
    }
}
