#ifndef _INFRA_VRAM_MANAGER_H_
#define _INFRA_VRAM_MANAGER_H_

#include <tonc.h>
#include <list>
#include <vector>
#include "vram_surface.h"
#include "vram_screen_block.h"

#ifndef CHAR_BLOCK_OBJ
#define CHAR_BLOCK_OBJ 4
#endif

class VramManager final {
    public:
        struct node {
            u32 base_ptr;
            u32 size;
        };
        static VramManager& get_instance();
        void reset();
        VramSurface& allocate_surface(const u8 char_block_id, const u8 tile_width, const u8 tile_height, const bool bpp8 = false);
        VramScreenBlockRegular& allocate_screen_block_regular(const u16 size_def /* BG_REG_?x? */);
        VramScreenBlockAffine& allocate_screen_block_affine(const u16 size_def /* BG_AFF_?x? */);
    private:
        VramManager();
        ~VramManager();
        VramScreenBlock& allocate_screen_block(const u16 size_def /* BG_REG_?x? or BG_AFF_?x? */, const bool affine = false);
        void deallocate_surface(VramSurface *surface, void *ptr, u32 size);
        void deallocate_screen_block(VramScreenBlock *screen_block, void *ptr, u32 size);
        void deallocate_vram(void *p, u32 size);

        bool resetting = false;
        std::list<node> unused_vram;
        std::vector<VramSurface*> allocated_surfaces;
        std::vector<VramScreenBlock*> allocated_screen_blocks;

        friend class VramSurface;
        friend class VramSurface4Bpp;
        // friend class VramSurface8Bpp;
        friend class VramScreenBlock;
};

extern VramManager& vram_manager;

INLINE void clamp_rect(s16 &x, s16 &y, u16 &w, u16 &h, u16 max_width, u16 max_height) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > max_width) { w = max_width - x; }
    if (y + h > max_height) { h = max_height - y; }
}

class VramControl {
    public:
        inline static void set_mode(u16 mode) {
            REG_DISPCNT = (REG_DISPCNT & ~DCNT_MODE_MASK) | mode;
        }
        inline static void set_obj_mapping_mode(u16 mode) {
            REG_DISPCNT = (REG_DISPCNT & ~DCNT_OBJ_1D) | mode;
        }
        inline static void set_obj_visible(bool visible) {
            REG_DISPCNT = visible ? (REG_DISPCNT | DCNT_OBJ) : (REG_DISPCNT & ~DCNT_OBJ);
        }
};

#endif
