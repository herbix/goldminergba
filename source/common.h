#ifndef _COMMON_H_
#define _COMMON_H_

#include <tonc_types.h>

#define PALETTE_TOP_PANEL  0
#define PALETTE_SHOP       1
#define PALETTE_SHOP_DESC  2
#define PALETTE_INFO_BOARD 3
#define PALETTE_BG         4  // 4-15
#define PALETTE_TITLE      16 // 16-27
#define NUM_BG_PALETTE     28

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

#define INFO_SCENE_BOARD_COLOR 54
#define INFO_SCENE_TEXT_COLOR  INFO_SCENE_BOARD_COLOR + 2

#define ITEM_WEIGHT(w) Fixed::from_FIXED(float2fx((w) * 0.5))

#define SHOP_ITEM_DYNAMITE        0
#define SHOP_ITEM_STRENGTH_TONIC  1
#define SHOP_ITEM_LUCKY_CLOVER    2
#define SHOP_ITEM_ROCK_BOOK       3
#define SHOP_ITEM_BONE_BOOK       4
#define SHOP_ITEM_DIAMOND_POLISH  5

template<typename T>
INLINE T lerp_d4(T s, T t) {
    bool t_larger = t > s;
    T d = t_larger ? t - s : s - t;
    T step = d / 4;
    if (step == 0 && d != 0) {
        step = 1;
    }
    return t_larger ? s + step : s - step;
}

#endif