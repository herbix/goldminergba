#ifndef _GAME_H_
#define _GAME_H_

#include "infra/object.h"
#include "infra/util_object.h"
#include "infra/vram_bg.h"
#include "infra/sprite.h"
#include "infra/collision.h"
#include "item.h"
#include <vector>
#include <tonc_types.h>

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

// shop
// dynamite condition: <5 ? always : none, price: [1, 300] + level * 2
// strength tonic condition: 2/5, price: [100, 400)
// lucky clover condition: 2/5, price: [1, level * 50] + level * 2
// rock collector's book condition: 3/5, price: [1, 150]
// bone collector's book condition: 3/5, price: [1, 150]
// diamond polish condition: 1/2, price: [1, level * 100] + 200

struct game_state {
    u32 money;
    u32 money_target;
    u16 level;
    u16 time; // in frames, 60 frames = 1 second
    u16 num_dynamite;
    bool strength;
};

extern struct game_state game_state;

class TopPanel : public Container {
    public:
        TopPanel(const Scene &scene);
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
    private:
        VramRegularBg panel = VramRegularBg(2);
        SpriteRegular *money_sprite = nullptr;
        SpriteRegular *level_time_sprite = nullptr;
        SpriteRegular *bomb_sprite = nullptr;
        FontData font;
        u32 current_money;
        u32 current_money_target;
        u16 current_level;
        u16 current_time;
        u16 current_num_bomb;
};

class MineField : public Container {
    public:
        MineField(const Scene &scene);
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
        Item* get_intersecting_item(const CollisionZone &zone);
        std::vector<Item*> get_intersecting_items(const CollisionZone &zone);
        bool intersects_any_item(const CollisionZone &zone);
        Item* create_item(u8 item_type);
        Pig* create_pig(bool has_diamond);
    private:
        void generate_level(u16 level);
        VramRegularBg field_bg = VramRegularBg(3);
        std::vector<VramSurface*> item_surfaces;
        std::vector<VramSurface*> pig_anim_surfaces;
        friend class LevelGenerator;
};

class Player : public Container {
    public:
        enum player_state {
            SWING = 0,
            THROW = 1,
            DRAG = 2,
            COLLECT = 3,
            THROW_DYNAMITE = 4,
        };
        Player(const Scene &scene, MineField &mine_field);
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
        player_state get_state() const { return state; }
    private:
        MineField &mine_field;
        TimerSet timer_set;
        AnimSpriteV2 *player_sprite = nullptr;
        SpriteAffine *hook_sprite = nullptr;
        ObjAffine rope_affine = nullptr;
        VramSurface *rope_surface = nullptr;
        SpriteAffine *rope_head_sprite = nullptr;
        std::vector<SpriteAffine*> rope_sprites;

        Item *draging_item = nullptr;
        FIXED dragging_speed = int2fx(1);
        FIXED rope_length = int2fx(ROPE_LENGTH_MIN);

        u16 player_sprite_timer = 0;
        u16 rope_swing_timer = 0;

        player_state state;

        static constexpr u16 ROPE_SWING_TIMER_MAX = 300;
        static constexpr u8 ROPE_START_X = 120;
        static constexpr u8 ROPE_START_Y = 24;
        static constexpr u8 ROPE_LENGTH_MIN = 8;

        void update_rope_and_hook(FIXED swing_angle, FIXED sin_angle, FIXED cos_angle);
        void update_player_state(FIXED sin_angle, FIXED cos_angle);
        void do_collect_effect();
        void throw_dynamite();
};

class GameScene : public Scene {
    public:
        GameScene();
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
    private:
        TopPanel top_panel;
        MineField mine_field;
        Player player;
        FadeController fade_controller;
};

#endif