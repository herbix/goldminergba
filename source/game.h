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

class GameScene : public Scene {
    public:
        GameScene() : Scene() {}
        void draw() override;
        void update() override;
        void enter() override;
        void exit() override;
    private:
        VramRegularBg toppanel_bg = VramRegularBg(2);
        VramRegularBg bg = VramRegularBg(3);
        AnimSprite *player = nullptr;
        AffineSprite *asprite = nullptr;
        u8 player_anim_frame_cd = 0;
        u16 rotate = 0;
};

#endif