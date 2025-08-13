#include "vram_manager.h"

/*
VramSurface8Bpp::VramSurface8Bpp(VramManager& mgr, const u8 char_block_id, const u8 width, const u8 height, void *base_ptr, const u32 size)
    : VramSurface(mgr, char_block_id, width, height, base_ptr, size, base_ptr != nullptr ? ((u32)base_ptr - (MEM_VRAM + char_block_id * CBB_SIZE)) / 64 : 0) {
}

void VramSurface8Bpp::draw_image(ImageData &img, const s16 sx, const s16 sy, const s16 dx, const s16 dy, const u16 w, const u16 h) {
}
*/