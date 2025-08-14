#ifndef _INFRA_VRAM_MANAGER_H_
#define _INFRA_VRAM_MANAGER_H_

#include <tonc.h>
#include <list>
#include <vector>
#include "vram_surface.h"
#include "vram_screen_block.h"

struct vram_manager_node {
    u32 base_ptr;
    u32 size;
};

class VramManager final {
    public:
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
