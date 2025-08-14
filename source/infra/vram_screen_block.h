#ifndef _INFRA_VRAM_SCREEN_BLOCK_H_
#define _INFRA_VRAM_SCREEN_BLOCK_H_

#include <tonc.h>

class VramManager;

class VramScreenBlock {
    public:
        VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 width, const u8 height);
        void clear();
        virtual ~VramScreenBlock();
        void* const base_ptr;
        const u16 sbb_id;
        const u16 sbb_size;
        const u16 size_def;
        const bool affine;
        const u8 width;
        const u8 height;
    private:
        VramManager& manager;
        const u32 size;

        VramScreenBlock(const VramScreenBlock&) = delete;
        VramScreenBlock& operator=(const VramScreenBlock&) = delete;
};

class VramScreenBlockRegular;
class VramScreenBlockRegularRowAccessor {
    public:
        VramScreenBlockRegularRowAccessor(VramScreenBlockRegular &block, const u16 y);
        SCR_ENTRY& operator[](const u16 x);
    private:
        VramScreenBlockRegular &block;
        const u16 y;
        const u8 sbb_base;
};

class VramScreenBlockRegular final : public VramScreenBlock {
    public:
        VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
        VramScreenBlockRegularRowAccessor operator[](const u16 y);
        void put_tilemap(TileMapData &tilemap, s16 x, s16 y, u16 w, u16 h);
};

class VramScreenBlockAffine final : public VramScreenBlock {
    public:
        VramScreenBlockAffine(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height);
};

#endif