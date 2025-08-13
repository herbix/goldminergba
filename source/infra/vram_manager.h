#ifndef _INFRA_VRAM_MANAGER_H_
#define _INFRA_VRAM_MANAGER_H_

#include <tonc.h>
#include <list>
#include <vector>
#include "image.h"

class VramManager;

class VramSurface {
    public:
        static const u32 TILE_SIZE = 8;
        virtual void clear(s16 x, s16 y, u16 w, u16 h) = 0;
        virtual void fill(s16 x, s16 y, u16 w, u16 h, u8 color_in_palette) = 0;
        virtual void draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h, bool transparent = false) = 0;
        virtual ~VramSurface();
        const u8 char_block_id;
        const u8 tile_width;
        const u8 tile_height;
        void* const base_ptr;
        const u16 base_index;
    private:
        VramSurface(const VramSurface&) = delete;
        VramSurface& operator=(const VramSurface&) = delete;
    protected:
        VramSurface(VramManager& mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size, const u16 base_index);
        VramManager& manager;
        const u32 size;

};

class VramSurface4Bpp final : public VramSurface {
    public:
        VramSurface4Bpp(VramManager &mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size);
        void clear(s16 x, s16 y, u16 w, u16 h) override;
        void fill(s16 x, s16 y, u16 w, u16 h, u8 color_in_palette) override;
        void draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h, bool transparent = false) override;
    private:
        void draw_image_transparent(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
};

typedef VramSurface4Bpp VramSurface8Bpp;
/*
class VramSurface8Bpp : public VramSurface {
    public:
        VramSurface8Bpp(VramManager &mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size);
        void draw_image(ImageData &img, const s16 sx, const s16 sy, const s16 dx, const s16 dy, const u16 w, const u16 h) override;
    private:
};
*/

class VramScreenBlock final {
    public:
        VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size);
        ~VramScreenBlock();
        void* const base_ptr;
        const u16 sbb_id;
        const u16 sbb_size;
    private:
        VramManager& manager;
        const u32 size;

        VramScreenBlock(const VramScreenBlock&) = delete;
        VramScreenBlock& operator=(const VramScreenBlock&) = delete;
};

struct vram_manager_node {
    u32 base_ptr;
    u32 size;
};

class VramManager final {
    public:
        static VramManager& get_instance();
        void reset();
        VramSurface& allocate_surface(const u8 char_block_id, const u8 tile_width, const u8 tile_height, const bool bpp8 = false);
        VramScreenBlock& allocate_screen_block(const u8 num_sbb);
    private:
        VramManager();
        ~VramManager();
        void deallocate_surface(VramSurface *surface, void *ptr, u32 size);
        void deallocate_screen_block(VramScreenBlock *screen_block, void *ptr, u32 size);
        void deallocate_vram(void *p, u32 size);

        bool resetting = false;
        std::list<vram_manager_node> unused_vram;
        std::vector<VramSurface*> allocated_surfaces;
        std::vector<VramScreenBlock*> allocated_screen_blocks;

        friend class VramSurface;
        friend class VramSurface4Bpp;
        // friend class VramSurface8Bpp;
        friend class VramScreenBlock;
};

extern VramManager& vram_manager;

#endif
