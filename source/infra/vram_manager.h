#ifndef _VRAM_MANAGER_H_
#define _VRAM_MANAGER_H_

#include <tonc.h>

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
};

class VramScreenBlock {

};

struct vram_manager_node {
    struct vram_manager_node *prev;
    struct vram_manager_node *next;
    u32 base_ptr;
    u32 size;
};

struct vram_manager_node_list {
    struct vram_manager_node head;
    struct vram_manager_node tail;
};

class VramManager {
    public:
        static VramManager& get_instance();
        void reset();
        VramSurface& allocate_surface(const u8 char_block_id, const u8 width, const u8 height, const bool bpp8 = false);
        VramScreenBlock& allocate_screen_block(const u8 num_sbb);
    private:
        VramManager();
        struct vram_manager_node_list unused_vram;
        void deallocate_vram(void *ptr, u32 size);

        friend class VramSurface;
};

extern VramManager &vram_manager;

#endif
