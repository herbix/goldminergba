#ifndef _INFRA_VRAM_MANAGER_H_
#define _INFRA_VRAM_MANAGER_H_

#include <tonc.h>
#include <list>
#include <vector>

class VramManager;

class VramSurface {
    public:
        VramSurface(VramManager &mgr, const u8 char_block_id, const u8 width, const u8 height, const bool bpp8, void *base_ptr, const u32 size);
        ~VramSurface();
    private:
        VramManager& manager;
        const u8 char_block_id;
        const u8 width;
        const u8 height;
        const bool bpp8;
        void* const base_ptr;
        const u32 size;
        const u16 base_index;

        VramSurface(const VramSurface&) = delete;
        VramSurface& operator=(const VramSurface&) = delete;
};

class VramScreenBlock {
    public:
        VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size);
        ~VramScreenBlock();
    private:
        VramManager& manager;
        void* const base_ptr;
        const u32 size;
        const u16 sbb_id;
        const u16 sbb_size;

        VramScreenBlock(const VramScreenBlock&) = delete;
        VramScreenBlock& operator=(const VramScreenBlock&) = delete;
};

struct vram_manager_node {
    u32 base_ptr;
    u32 size;
};

class VramManager {
    public:
        static VramManager& get_instance();
        void reset();
        VramSurface& allocate_surface(const u8 char_block_id, const u8 width, const u8 height, const bool bpp8 = false);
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
        friend class VramScreenBlock;
};

extern VramManager& vram_manager;

#endif
