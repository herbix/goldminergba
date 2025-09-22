#ifndef _GAME_H_
#define _GAME_H_

#include "common.h"
#include "infra/object.h"
#include "infra/util_object.h"
#include "infra/vram_bg.h"
#include "infra/sprite.h"
#include "infra/collision.h"
#include "item.h"
#include <vector>
#include <tonc_types.h>

class TopPanel : public Container {
    public:
        TopPanel();
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
    private:
        VramRegularBg panel;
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
        MineField();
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
        VramRegularBg field_bg;
        std::vector<VramSurface*> item_surfaces;
        std::vector<VramSurface*> pig_anim_surfaces;
        friend class LevelGenerator;
};

class GameScene;

class Player : public Container {
    public:
        enum player_state {
            SWING = 0,
            THROW = 1,
            DRAG = 2,
            COLLECT = 3,
            THROW_DYNAMITE = 4,
        };
        Player(GameScene &game_scene);
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
        player_state get_state() const { return state; }
    private:
        GameScene &game_scene;
        AnimSpriteV2 *player_sprite = nullptr;
        AnimSpriteV2 *hook_sprite_left = nullptr;
        AnimSpriteV2 *hook_sprite_right = nullptr;
        ObjAffine rope_affine = nullptr;
        VramSurface *rope_surface = nullptr;
        SpriteAffine *rope_head_sprite = nullptr;
        std::vector<SpriteAffine*> rope_sprites;

        Item *draging_item = nullptr;
        Fixed dragging_speed = 1;
        Fixed rope_length = ROPE_LENGTH_MIN;

        u16 player_sprite_timer = 0;
        u16 rope_swing_timer = 0;

        player_state state;

        static constexpr u16 ROPE_SWING_TIMER_MAX = 300;
        static constexpr u8 ROPE_START_X = 120;
        static constexpr u8 ROPE_START_Y = 24;
        static constexpr u8 ROPE_LENGTH_MIN = 8;

        void update_rope_and_hook(Fixed swing_angle, Fixed sin_angle, Fixed cos_angle);
        void update_player_state(Fixed sin_angle, Fixed cos_angle);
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
        bool is_exiting_game_scene() const { return exiting_game_scene; }
        TimerSet& get_timer_set() { return timer_set; }
        MineField& get_mine_field() { return mine_field; }
    private:
        void exit_level();
        TopPanel top_panel;
        MineField mine_field;
        Player player;
        TimerSet timer_set;
        bool exiting_game_scene = false;
        bool paused = false;
};

#endif