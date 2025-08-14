#include "vram_surface.h"
#include "vram_manager.h"

VramSurface::VramSurface(VramManager& mgr, const u8 char_block_id, const u8 width, const u8 height, void *base_ptr, const u32 size, const u16 base_index, const bool bpp8)
    : char_block_id(char_block_id), tile_width(width), tile_height(height), bpp8(bpp8),
      base_ptr(base_ptr), base_index(base_index), manager(mgr), size(size) {
}

VramSurface::~VramSurface() {
    manager.deallocate_surface(this, base_ptr, size);
}
