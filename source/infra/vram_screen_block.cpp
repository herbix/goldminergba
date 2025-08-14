#include "vram_manager.h"

//==================================================
// VramScreenBlock
//==================================================

VramScreenBlock::VramScreenBlock(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const bool affine, const u8 width, const u8 height)
    : base_ptr(base_ptr), 
    sbb_id(base_ptr != nullptr ? ((u32)base_ptr - MEM_VRAM) / SBB_SIZE : 0),
    sbb_size(size / SBB_SIZE), size_def(size_def), affine(affine), width(width), height(height),
    manager(mgr), size(size) {
}

VramScreenBlock::~VramScreenBlock() {
    manager.deallocate_screen_block(this, base_ptr, size);
}

void VramScreenBlock::clear() {
    CpuFastSet(0, base_ptr, (size / 4) | CS_CPY32);
}

//==================================================
// VramScreenBlockRegular
//==================================================

VramScreenBlockRegularRowAccessor::VramScreenBlockRegularRowAccessor(VramScreenBlockRegular &block, const u16 y)
    : block(block), y(y), sbb_base((block.width / 32) * (y / 32)) {}

SCR_ENTRY& VramScreenBlockRegularRowAccessor::operator[](const u16 x) {
    u8 sbb = sbb_base + ((x & (block.width - 1)) / 32);
    return ((SCR_ENTRY*)block.base_ptr)[sbb * 1024 + (y % 32) * 32 + x % 32];
}

VramScreenBlockRegular::VramScreenBlockRegular(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height)
    : VramScreenBlock(mgr, base_ptr, size, size_def, false, width, height) {
}

VramScreenBlockRegularRowAccessor VramScreenBlockRegular::operator[](const u16 y) {
    return VramScreenBlockRegularRowAccessor(*this, y & (height - 1));
}

void VramScreenBlockRegular::put_tilemap(TileMapData &tilemap, s16 x, s16 y, u16 w, u16 h) {
    // TODO
}

//==================================================
// VramScreenBlockAffine
//==================================================

VramScreenBlockAffine::VramScreenBlockAffine(VramManager &mgr, void *base_ptr, const u32 size, const u16 size_def, const u8 width, const u8 height)
    : VramScreenBlock(mgr, base_ptr, size, size_def, true, width, height) {
}
