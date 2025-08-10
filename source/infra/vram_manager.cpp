#include <stdexcept>
#include "vram_manager.h"

static void init_vram_manager_node(struct vram_manager_node_list &list) {
    struct vram_manager_node &next = *new struct vram_manager_node;

    list.head.prev = nullptr;
    list.head.next = &next;
    list.tail.prev = &next;
    list.tail.next = nullptr;

    next.base_ptr = MEM_VRAM;
    next.size = VRAM_BG_SIZE + VRAM_OBJ_SIZE;
    next.next = &list.tail;
    next.prev = &list.head;
}

static u32 align_pointer(u32 ptr, u32 alignment) {
    return (ptr + alignment - 1) & (~(alignment - 1));
}

static void split_vram_manager_node(struct vram_manager_node &node, u32 start_ptr, u32 size) {
    if (start_ptr == node.base_ptr) {
        if (size == node.size) {
            node.prev->next = node.next;
            node.next->prev = node.prev;
            delete &node;
        } else {
            node.base_ptr = node.base_ptr + size;
            node.size -= size;
        }
        return;
    }

    u32 new_size = (node.size + node.base_ptr) - (start_ptr + size);
    if (new_size > 0) {
        struct vram_manager_node *new_node = new struct vram_manager_node;
        new_node->base_ptr = start_ptr + size;
        new_node->size = node.size - (new_node->base_ptr - node.base_ptr);
        new_node->next = node.next;
        new_node->prev = &node;
        new_node->next->prev = new_node;
        new_node->prev->next = new_node;
    }

    node.size = start_ptr - node.base_ptr;
}

VramManager &vram_manager = VramManager::get_instance();

VramManager& VramManager::get_instance() {
    static VramManager instance;
    return instance;
}

VramManager::VramManager() {
    init_vram_manager_node(unused_vram);
}

void VramManager::reset() {
    struct vram_manager_node *current = unused_vram.head.next;
    while (current != &unused_vram.tail) {
        struct vram_manager_node *next = current->next;
        delete current;
        current = next;
    }
    init_vram_manager_node(unused_vram);
}

VramSurface& VramManager::allocate_surface(const u8 char_block_id, const u8 width, const u8 height, const bool bpp8) {
    u32 from = MEM_VRAM + char_block_id * CBB_SIZE;
    u32 to = MEM_VRAM + (char_block_id + (char_block_id < 4 ? 1 : 2)) * CBB_SIZE;
    u32 tile_size = bpp8 ? 64 : 32;
    u32 size = tile_size * width * height;

    struct vram_manager_node *current = unused_vram.head.next;
    u32 aligned_base_ptr;
    while (current != &unused_vram.tail) {
        aligned_base_ptr = align_pointer(current->base_ptr, tile_size);
        u32 end_ptr = aligned_base_ptr + size;
        if (aligned_base_ptr >= from && end_ptr <= to && ((u32)end_ptr - (u32)current->base_ptr) <= current->size) {
            break;
        }
        current = current->next;
    }

    if (current == &unused_vram.tail) {
        return *new VramSurface(*this, char_block_id, width, height, bpp8, nullptr, 0);
    }

    split_vram_manager_node(*current, aligned_base_ptr, size);
    return *new VramSurface(*this, char_block_id, width, height, bpp8, (void*)aligned_base_ptr, size);
}

VramScreenBlock& VramManager::allocate_screen_block(const u8 num_sbb) {
    u32 size = num_sbb * SBB_SIZE;
    u32 from = MEM_VRAM + VRAM_BG_SIZE - size;

    struct vram_manager_node *current = unused_vram.tail.prev;
    while (current != &unused_vram.head) {
        while (current->base_ptr <= from) {
            if (current->base_ptr + current->size >= from + size) {
                goto found;
            }
            from -= SBB_SIZE;
        }
        current = current->prev;
    }

    // return *new VramScreenBlock();
    found:

    split_vram_manager_node(*current, from, size);
    return *new VramScreenBlock();
}

void VramManager::deallocate_vram(void *p, u32 size) {
    u32 ptr = (u32)p;
    struct vram_manager_node *current = unused_vram.head.next;
    while (current != &unused_vram.tail) {
        if (current->base_ptr > ptr) {
            break;
        }
        current = current->next;
    }

    if (current->prev != &unused_vram.head && current->prev->base_ptr + current->prev->size == ptr) {
        current->prev->size += size;
        if (current != &unused_vram.tail && current->base_ptr == ptr + size) {
            current->prev->size += current->size;
            current->prev->next = current->next;
            current->next->prev = current->prev;
            delete current;
        }
        return;
    }

    if (current != &unused_vram.tail && current->base_ptr == ptr + size) {
        current->base_ptr = ptr;
        current->size += size;
        return;
    }

    struct vram_manager_node *new_node = new struct vram_manager_node;
    new_node->base_ptr = ptr;
    new_node->size = size;
    new_node->next = current;
    new_node->prev = current->prev;
    new_node->prev->next = new_node;
    new_node->next->prev = new_node;
}

VramSurface::VramSurface(VramManager& mgr, const u8 char_block_id, const u8 width, const u8 height, const bool bpp8, void *base_ptr, const u32 size)
    : manager(mgr), char_block_id(char_block_id), width(width), height(height), bpp8(bpp8), base_ptr(base_ptr), size(size),
    base_index(base_ptr != nullptr ? ((u32)base_ptr - (MEM_VRAM + char_block_id * CBB_SIZE)) / (bpp8 ? 64 : 32) : 0) {
}

VramSurface::~VramSurface() {
    if (base_ptr != nullptr && size > 0) {
        manager.deallocate_vram(base_ptr, size);
    }
}