#ifndef _INFRA_VRAM_SCREEN_BLOCK_H_
#define _INFRA_VRAM_SCREEN_BLOCK_H_

#include <tonc.h>
#include "bin_data.h"
#include "vram_surface.h"

class VramManager;

class VramScreenBlock {
    public:
        void clear();
        virtual ~VramScreenBlock();
        void* const base_ptr;
        const u16 sbb_id;
        const u16 sbb_size;
        const u16 size_def;
        const bool affine;
        const u8 tile_width;
        const u8 tile_height;
    protected:
        VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 tile_width, const u8 tile_height);
    private:
        VramManager& manager;
        const u32 size;

        VramScreenBlock(const VramScreenBlock&) = delete;
        VramScreenBlock& operator=(const VramScreenBlock&) = delete;
};

class VramScreenBlockRegular final : public VramScreenBlock {
    public:
        class RowAccessor {
            public:
                RowAccessor(VramScreenBlockRegular &block, const u16 y)
                    : block(block), y(y % 32), sbb_base((block.tile_width / 32) * (y / 32)) {}
                SCR_ENTRY& operator[](const u16 x) {
                    u8 sbb = sbb_base + ((x & (block.tile_width - 1)) / 32);
                    return ((SCR_ENTRY*)block.base_ptr)[sbb * 1024 + y * 32 + x % 32];
                }
            private:
                VramScreenBlockRegular &block;
                const u16 y;
                const u8 sbb_base;
        };
        inline RowAccessor operator[](const u16 y) {
            return RowAccessor(*this, y & (tile_height - 1));
        }
        using VramScreenBlock::clear;
        void clear(s16 x, s16 y, u16 w, u16 h);
        void fill(s16 x, s16 y, u16 w, u16 h, SCR_ENTRY entry);
        void put_surface(VramSurface &surface, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void put_tilemap(VramSurface &tileset, TileMapData &tilemap, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
    private:
        VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
        friend class VramManager;
};

class VramScreenBlockAffine final : public VramScreenBlock {
    public:
        class ItemAccessor {
            public:
                ItemAccessor(SCR_AFF_ENTRY *ptr)
                    : ptr((u16*)((u32)ptr & ~1)), second_byte((u32)ptr & 1) {}
                SCR_AFF_ENTRY operator=(const SCR_AFF_ENTRY v) {
                    u16 value = *ptr;
                    if (second_byte) {
                        *ptr = (value & 0xFF) | (v << 8);
                    } else {
                        *ptr = (value & 0xFF00) | v;
                    }
                    return v;
                }
                operator SCR_AFF_ENTRY() const {
                    return *ptr >> (second_byte ? 8 : 0) & 0xFF;
                }
            private:
                u16* const ptr;
                const bool second_byte;
        };
        class RowAccessor {
            public:
                RowAccessor(VramScreenBlockAffine &block, const u16 y)
                    : block(block), y_mul_width(y * block.tile_width) {}
                ItemAccessor operator[](const u16 x) {
                    return ItemAccessor(&((SCR_AFF_ENTRY*)block.base_ptr)[y_mul_width + (x & (block.tile_width - 1))]);
                }
            private:
                VramScreenBlockAffine &block;
                const u16 y_mul_width;
        };
        inline RowAccessor operator[](const u16 y) {
            return RowAccessor(*this, y & (tile_height - 1));
        }
        using VramScreenBlock::clear;
        void clear(s16 x, s16 y, u16 w, u16 h);
        void fill(s16 x, s16 y, u16 w, u16 h, SCR_AFF_ENTRY entry);
        void put_surface(VramSurface8Bpp &surface, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void put_tilemap(VramSurface8Bpp &tileset, TileMapData &tilemap, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
    private:
        VramScreenBlockAffine(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
        friend class VramManager;
};

#endif