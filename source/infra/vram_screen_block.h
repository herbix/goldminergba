#ifndef _INFRA_VRAM_SCREEN_BLOCK_H_
#define _INFRA_VRAM_SCREEN_BLOCK_H_

#include <tonc.h>
#include "bin_data.h"
#include "vram_surface.h"

class VramManager;

class VramScreenBlock {
    public:
        void clear();
        void clear(s16 x, s16 y, u16 w, u16 h);
        virtual ~VramScreenBlock();
        void* const base_ptr;
        const u16 sbb_id;
        const u16 sbb_size;
        const u16 size_def;
        const bool affine;
        const u8 width;
        const u8 height;
    protected:
        VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 width, const u8 height);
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
                RowAccessor(VramScreenBlockRegular &block, const u16 y);
                inline SCR_ENTRY& operator[](const u16 x);
            private:
                VramScreenBlockRegular &block;
                const u16 y;
                const u8 sbb_base;
        };
        inline RowAccessor operator[](const u16 y);
        void put_surface(VramSurface &surface, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void put_tilemap(VramSurface &tileset, TileMapData &tilemap, u8 palette_index, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
    private:
        VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
        friend class VramManager;
};

inline SCR_ENTRY& VramScreenBlockRegular::RowAccessor::operator[](const u16 x) {
    u8 sbb = sbb_base + ((x & (block.width - 1)) / 32);
    return ((SCR_ENTRY*)block.base_ptr)[sbb * 1024 + y * 32 + x % 32];
}

inline VramScreenBlockRegular::RowAccessor VramScreenBlockRegular::operator[](const u16 y) {
    return RowAccessor(*this, y & (height - 1));
}

class VramScreenBlockAffine final : public VramScreenBlock {
    private:
        VramScreenBlockAffine(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
        friend class VramManager;
};

#endif