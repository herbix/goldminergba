#include "vram_bg.h"

//==================================================
// VramRegularBg
//==================================================

VramRegularBg::VramRegularBg(const u8 bg_id)
    : bg_id(bg_id) {
}

void VramRegularBg::set_offset(s16 x, s16 y) {
    REG_BG_OFS[bg_id].x = x;
    REG_BG_OFS[bg_id].y = y;
}

void VramRegularBg::set_screen_block(VramScreenBlockRegular &screen_block, VramSurface &surface, u8 priority) {
    REG_BGCNT[bg_id] = BG_SBB(screen_block.sbb_id) | BG_CBB(surface.char_block_id) | BG_PRIO(priority) | screen_block.size_def | (surface.bpp8 ? BG_8BPP : BG_4BPP);
}

void VramRegularBg::set_visible(bool visible) {
    if (visible) {
        REG_DISPCNT |= (DCNT_BG0 << bg_id);
    } else {
        REG_DISPCNT &= ~(DCNT_BG0 << bg_id);
    }
}

//==================================================
// VramAffineBg
//==================================================

VramAffineBg::VramAffineBg(const u8 bg_id)
    : bg_id(bg_id) {
}

void VramAffineBg::set_screen_block(VramScreenBlockAffine &screen_block, VramSurface8Bpp &surface, u8 priority) {
    REG_BGCNT[bg_id] = BG_SBB(screen_block.sbb_id) | BG_CBB(surface.char_block_id) | BG_PRIO(priority) | screen_block.size_def | BG_8BPP;
}

void VramAffineBg::set_visible(bool visible) {
    if (visible) {
        REG_DISPCNT |= (DCNT_BG0 << bg_id);
    } else {
        REG_DISPCNT &= ~(DCNT_BG0 << bg_id);
    }
}