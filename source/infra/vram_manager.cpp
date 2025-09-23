#include <list>
#include <vector>
#include <algorithm>
#include "vram_manager.h"
#include "debug.h"

VramManager vram_manager;
VramControl vram_control;

static void init_vram_manager_node(std::list<VramManager::node> &list) {
    list.push_back({ .base_ptr = MEM_VRAM, .size = VRAM_BG_SIZE + VRAM_OBJ_SIZE });
}

static u32 align_pointer(u32 ptr, u32 alignment) {
    return (ptr + alignment - 1) & (~(alignment - 1));
}

static void split_vram_manager_node(std::list<VramManager::node> &unused_vram, std::list<VramManager::node>::iterator &it, u32 start_ptr, u32 size) {
    nocash_printf("split_vram_manager_node: it->base_ptr %x, it->size %x, start_ptr %x, size %x, unused_vram.size %u\n", it->base_ptr, it->size, start_ptr, size, unused_vram.size());

    if (start_ptr == it->base_ptr) {
        if (size == it->size) {
            unused_vram.erase(it);
        } else {
            it->base_ptr += size;
            it->size -= size;
        }
        return;
    }

    u32 new_size = (it->size + it->base_ptr) - (start_ptr + size);

    nocash_printf("split_vram_manager_node: new_size %x\n", new_size);

    if (new_size > 0) {
        std::list<VramManager::node>::iterator it2 = std::next(it, 1);
        nocash_printf("split_vram_manager_node insert base_ptr %x, size %x\n", start_ptr + size, new_size);
        unused_vram.insert(it2, { .base_ptr = start_ptr + size, .size = new_size });
    }

    it->size = start_ptr - it->base_ptr;

    nocash_printf("split_vram_manager_node: it->base_ptr %x, it->size %x, unused_vram.size %u\n", it->base_ptr, it->size, unused_vram.size());
}

VramManager::VramManager() {
    dma3_fill((void*)MEM_VRAM, 0, VRAM_BG_SIZE + VRAM_OBJ_SIZE);
    init_vram_manager_node(unused_vram);
}

void VramManager::reset() {
    resetting = true;
    for (VramSurface* item : allocated_surfaces) {
        item->clear();
        delete item;
    }
    for (VramScreenBlock* item : allocated_screen_blocks) {
        item->clear();
        delete item;
    }
    unused_vram.clear();
    allocated_surfaces.clear();
    allocated_screen_blocks.clear();
    init_vram_manager_node(unused_vram);
    resetting = false;
}

VramManager::~VramManager() {
    resetting = true;
    for (VramSurface* item : allocated_surfaces) {
        item->clear();
        delete item;
    }
    for (VramScreenBlock* item : allocated_screen_blocks) {
        item->clear();
        delete item;
    }
    resetting = false;
}

VramSurface& VramManager::allocate_surface(const u8 char_block_id, const u8 width, const u8 height, const bool bpp8) {
    u32 from = MEM_VRAM + char_block_id * CBB_SIZE;
    u8 to_char_block_index = char_block_id + 2 * (bpp8 ? 2 : 1);
    u32 to = MEM_VRAM + (char_block_id == CHAR_BLOCK_OBJ ? 6 : (to_char_block_index > 4 ? 4 : to_char_block_index)) * CBB_SIZE;
    u32 tile_size = bpp8 ? 64 : 32;
    u32 size = tile_size * width * height;

    std::list<node>::iterator it = unused_vram.begin();
    u32 aligned_base_ptr = 0;
    while (it != unused_vram.end()) {
        struct node &current = *it;
        aligned_base_ptr = align_pointer(MAX(current.base_ptr, from), tile_size);
        u32 end_ptr = aligned_base_ptr + size;
        if (end_ptr <= to && end_ptr <= current.base_ptr + current.size) {
            break;
        }
        it++;
    }

    nocash_printf("Allocating surface: from %x, size %x, not_found %d.\n", aligned_base_ptr, size, it == unused_vram.end());

    VramSurface *result;
    if (it == unused_vram.end()) {
        if (bpp8) {
            result = new VramSurface8Bpp(char_block_id, width, height, nullptr, 0);
        } else {
            result = new VramSurface4Bpp(char_block_id, width, height, nullptr, 0);
        }
    } else {
        split_vram_manager_node(unused_vram, it, aligned_base_ptr, size);
        if (bpp8) {
            result = new VramSurface8Bpp(char_block_id, width, height, (void*)aligned_base_ptr, size);
        } else {
            result = new VramSurface4Bpp(char_block_id, width, height, (void*)aligned_base_ptr, size);
        }
    }

    allocated_surfaces.push_back(result);
    return *result;
}

VramScreenBlockRegular& VramManager::allocate_screen_block_regular(const u16 size_def) {
    return static_cast<VramScreenBlockRegular&>(allocate_screen_block(size_def, false));
}

VramScreenBlockAffine& VramManager::allocate_screen_block_affine(const u16 size_def) {
    return static_cast<VramScreenBlockAffine&>(allocate_screen_block(size_def, true));
}

VramScreenBlock& VramManager::allocate_screen_block(const u16 size_def, const bool affine) {
    u8 width, height, num_sbb;
    if (!affine) {
        switch (size_def) {
            case BG_REG_32x64: width = 32; height = 64; num_sbb = 2; break;
            case BG_REG_64x32: width = 64; height = 32; num_sbb = 2; break;
            case BG_REG_64x64: width = 64; height = 64; num_sbb = 4; break;
            default: width = 32; height = 32; num_sbb = 1; break;
        }
    } else {
        switch (size_def) {
            case BG_AFF_32x32: width = 32; height = 32; num_sbb = 1; break;
            case BG_AFF_64x64: width = 64; height = 64; num_sbb = 2; break;
            case BG_AFF_128x128: width = 128; height = 128; num_sbb = 8; break;
            default: width = 16; height = 16; num_sbb = 1; break;
        }
    }

    u32 size = num_sbb * SBB_SIZE;
    u32 from = MEM_VRAM + VRAM_BG_SIZE - size;

    std::list<node>::iterator it = unused_vram.end();
    bool not_found = false;
    while (it != unused_vram.begin()) {
        it--;
        while (it->base_ptr <= from) {
            if (it->base_ptr + it->size >= from + size) {
                goto found;
            }
            from -= SBB_SIZE;
        }
    }

    not_found = true;
    found:

    nocash_printf("Allocating screen block: from %x, size %x, not_found %d.\n", from, size, not_found);

    VramScreenBlock *result;
    if (not_found) {
        if (affine) {
            result = new VramScreenBlockAffine(nullptr, 0, size_def, 0, 0);
        } else {
            result = new VramScreenBlockRegular(nullptr, 0, size_def, 0, 0); // TODO
        }
    } else {
        split_vram_manager_node(unused_vram, it, from, size);
        if (affine) {
            result = new VramScreenBlockAffine((void*)from, size, size_def, width, height);
        } else {
            result = new VramScreenBlockRegular((void*)from, size, size_def, width, height);
        }
    }

    allocated_screen_blocks.push_back(result);
    return *result;
}

void VramManager::deallocate_surface(VramSurface &surface) {
    void *ptr = surface.base_ptr;
    u32 size = surface.size;
    nocash_printf("Deallocating surface: ptr %x, size %x. resetting %d.\n", (u32)ptr, size, resetting);
    if (!resetting) {
        allocated_surfaces.erase(std::remove(allocated_surfaces.begin(), allocated_surfaces.end(), &surface), allocated_surfaces.end());
        surface.clear();
        deallocate_vram(ptr, size);
        delete &surface;
    }
}

void VramManager::deallocate_screen_block(VramScreenBlock &screen_block) {
    void *ptr = screen_block.base_ptr;
    u32 size = screen_block.size;
    nocash_printf("Deallocating screen block: ptr %x, size %x. resetting %d.\n", (u32)ptr, size, resetting);
    if (!resetting) {
        allocated_screen_blocks.erase(std::remove(allocated_screen_blocks.begin(), allocated_screen_blocks.end(), &screen_block), allocated_screen_blocks.end());
        screen_block.clear();
        deallocate_vram(ptr, size);
        delete &screen_block;
    }
}

void VramManager::deallocate_vram(void *p, u32 size) {
    if (resetting || p == nullptr || size == 0) {
        return;
    }

    u32 ptr = (u32)p;
    std::list<node>::iterator it = unused_vram.begin();
    while (it != unused_vram.end()) {
        if (it->base_ptr > ptr) {
            break;
        }
        it++;
    }

    std::list<node>::iterator prev_it = std::prev(it, 1);
    if (prev_it != unused_vram.begin() && prev_it->base_ptr + prev_it->size == ptr) {
        prev_it->size += size;
        if (it != unused_vram.end() && it->base_ptr == ptr + size) {
            prev_it->size += it->size;
            unused_vram.erase(it);
        }
        return;
    }

    if (it != unused_vram.end() && it->base_ptr == ptr + size) {
        it->base_ptr = ptr;
        it->size += size;
        return;
    }

    unused_vram.insert(it, { .base_ptr = ptr, .size = size });
}
