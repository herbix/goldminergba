#ifndef _GAME_H_
#define _GAME_H_

#include "infra/object.h"
#include "infra/vram_bg.h"
#include "infra/sprite.h"

#define PALETTE_BG_1      0
#define PALETTE_BG_2      1
#define PALETTE_BG_3      2
#define PALETTE_BG_4      3
#define PALETTE_TOP_PANEL 4

#define PALETTE_WHEEL 0
#define PALETTE_MINER 1
#define PALETTE_ITEM1 2
#define PALETTE_ITEM2 3
#define PALETTE_ITEM3 4

#define ITEM_ROCK_2    0
#define ITEM_ROCK_1    1
#define ITEM_GOLD_25   2
#define ITEM_GOLD_20   3
#define ITEM_GOLD_14   4
#define ITEM_GOLD_8    5
#define ITEM_BAG       6
#define ITEM_SKULL     7
#define ITEM_BONE      8
#define ITEM_TNT       9
#define ITEM_DIAMOND   10
#define ITEM_BOMB      11
#define ITEM_ROCK_3    12

struct game_state {
    u32 money;
    u32 money_target;
    u16 level;
    u16 time; // in frames, 60 frames = 1 second
    u16 num_bomb;
};

class TopPanel;

class GameScene : public Scene {
    public:
        GameScene();
        void draw() override;
        void update() override;
        void enter() override;
        void exit() override;
        struct game_state game_state;
    private:
        TopPanel *top_panel;
        VramRegularBg bg = VramRegularBg(3);
};

class TopPanel : public Container {
    public:
        TopPanel(const Scene &scene, game_state &game_state);
        void draw() override;
        void update() override;
        void enter() override;
        void exit() override;
    private:
        VramRegularBg panel = VramRegularBg(2);
        struct game_state &game_state;
        Sprite *money_sprite = nullptr;
        Sprite *level_time_sprite = nullptr;
        Sprite *bomb_sprite = nullptr;
        FontData font;
        u32 current_money;
        u32 current_money_target;
        u16 current_level;
        u16 current_time;
        u16 current_num_bomb;
};

#endif