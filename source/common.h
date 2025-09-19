#ifndef _COMMON_H_
#define _COMMON_H_

#include <tonc_types.h>

#define PALETTE_BG_1      0
#define PALETTE_BG_2      1
#define PALETTE_BG_3      2
#define PALETTE_BG_4      3
#define PALETTE_TOP_PANEL 4
#define PALETTE_SHOP      5
#define PALETTE_SHOP_DESC 6
#define PALETTE_INFO_BG   7 // 7,8,9,10
#define PALETTE_INFO_BOARD 11
#define NUM_BG_PALETTE    12

#define PALETTE_WHEEL 0
#define PALETTE_MINER 1
#define PALETTE_ITEM1 2
#define PALETTE_ITEM2 3
#define PALETTE_ITEM3 4
#define PALETTE_TEXT  4

#define ITEM_ROCK_2      0
#define ITEM_ROCK_1      1
#define ITEM_GOLD_25     2
#define ITEM_GOLD_20     3
#define ITEM_GOLD_14     4
#define ITEM_GOLD_8      5
#define ITEM_BAG         6
#define ITEM_SKULL       7
#define ITEM_BONE        8
#define ITEM_TNT         9
#define ITEM_DIAMOND     10
#define ITEM_PIG         11
#define ITEM_PIG_DIAMOND 12

#define ITEM_IMG_DYNAMITE      11
#define ITEM_IMG_TNT_REMAINING 12
#define ITEM_IMG_STRENGTH      13

#define FONT_COLOR_GREEN  10
#define FONT_COLOR_RED    9

#define ITEM_WEIGHT(w) float2fx((w) * 0.5)

#define SHOP_ITEM_DYNAMITE        0
#define SHOP_ITEM_STRENGTH_TONIC  1
#define SHOP_ITEM_LUCKY_CLOVER    2
#define SHOP_ITEM_ROCK_BOOK       3
#define SHOP_ITEM_BONE_BOOK       4
#define SHOP_ITEM_DIAMOND_POLISH  5

struct game_state {
    u32 money;
    u32 money_target;
    u16 level;
    u16 time; // in frames, 60 frames = 1 second
    u16 num_dynamite;
    bool strength;
    bool strength_tonic;
    bool lucky_clover;
    bool rock_collector_book;
    bool bone_collector_book;
    bool diamond_polish;
};

extern struct game_state game_state;

INLINE s16 lerp_d4(s16 s, s16 t) {
    s16 d = t - s;
    s16 step = d / 4;
    if (step == 0 && d != 0) {
        step = d > 0 ? 1 : -1;
    }
    return s + step;
}

#endif