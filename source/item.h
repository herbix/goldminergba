#ifndef _ITEM_H_
#define _ITEM_H_

#include "infra/object.h"
#include "infra/sprite.h"
#include "infra/collision.h"
#include <tonc_types.h>

// Gold25 $500
// Gold20 $250
// Gold14 $100
// Gold8  $50
// Rock small $11
// Rock big $20
// Pig $2
// Diamond $600
// Skull $20
// Bone $7
// TNT $1
//
// Rock book x3
// Bone book x20
// Diamond Polish x1.5
// Strength Tonic
// Dynamite
// Lucky Clover

class MineField;

class Item : public Object {
    public:
        enum Shape {
            RECTANGLE = 0,
            CIRCLE = 1,
        };
        enum CollectSound {
            NONE = 0, NORMAL, GOOD, BAD
        };
        enum Category {
            OTHER = 0, ROCK, BONE, DIAMOND
        };
        struct item_info {
            Fixed weight;
            u16 price;
            u16 width;
            u16 height;
            s8 sprite_x_offset;
            s8 sprite_y_offset;
            u8 palette;
            u8 shape;
            u8 category;
            u8 collect_sound;
        };
        Item(MineField &mine_field, item_info &info, VramSurface &image);
        Item(MineField &mine_field, item_info &info);
        ~Item() override { delete sprite; };
        void set_center_position(s16 x, s16 y);
        void update() override;
        void draw() override;
        virtual void start_drag(Fixed &weight);
        virtual void start_collect(SpriteRegular &collect_effect_sprite, u8 &target_x, u8 &target_y, bool &is_strength);
        virtual void complete_collect();
        virtual void on_exploded();
        const CollisionZone& get_collision_zone() const { return collision_zone; }
        const item_info &info;
    protected:
        virtual void set_sprite_position(s16 x, s16 y);
        CollisionZone collision_zone;
        SpriteRegular *sprite;
        MineField &mine_field;
        u16 price;
};

class Pig : public Item {
    public:
        Pig(MineField &mine_field, item_info &info, bool has_diamond, std::vector<VramSurface*> &anim_surfaces);
        ~Pig() override { delete sprite; }
        void set_move(bool face_left, u16 move_timer, u16 move_timer_max = 0);
        void update() override;
        void draw() override;
        void start_drag(Fixed &weight) override;

        static constexpr float max_move_speed = 0.6f;
    protected:
        void set_sprite_position(s16 x, s16 y) override;
    private:
        AnimSpriteV2 *sprite;
        Fixed move_speed = 0;
        Fixed move_accumulated = 0;
        u16 move_timer;
        u16 move_timer_max;
        bool has_diamond = false;
        bool face_left = false;
        bool dragged = false;
};

class TNT : public Item {
    public:
        TNT(MineField &mine_field, item_info &info, VramSurface &image, VramSurface &explode_image);
        ~TNT() override { delete explosion_sprite; }
        void update() override;
        void draw() override;
        void start_drag(Fixed &weight) override;
        void on_exploded() override;
    private:
        void trigger_explosion(bool keep_remaining);
        AnimDataV2 explosion_anim_data;
        AnimSpriteV2 *explosion_sprite;
        VramSurface &exploded_image;
        s16 explosion_center_x, explosion_center_y;
        u8 explode_timer = 0;
        bool exploded;
        bool keep_remaining;

        static constexpr u16 explode_timer_max = 30;
};

/*
Bag bonus on:
1/3 strength
1/3 bomb <= 3 ? bomb : [300, 600) gold
1/3 700 gold
off:
1/2 [1, 600] gold
1/6 strength
1/6 bomb <= 3 ? bomb : [100, 200) gold
1/6 800 gold

Bag weight:
1/4 random (1, 9)
1/4 random (-5, -1)
1/4 light
1/4 heavy
*/

class Bag : public Item {
    public:
        Bag(MineField &mine_field, item_info &info, VramSurface &image);
        void start_drag(Fixed &weight) override;
        void start_collect(SpriteRegular &collect_effect_sprite, u8 &target_x, u8 &target_y, bool &is_strength) override;
        void complete_collect() override;
    private:
        enum {
            GOLD, DYNAMITE, STRENGTH
        } type = GOLD;
};

#endif