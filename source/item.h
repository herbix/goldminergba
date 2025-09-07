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

class Item : public Object {
    public:
        enum Shape {
            RECTANGLE = 0,
            CIRCLE = 1,
        };
        struct item_info {
            FIXED weight;
            u16 price;
            u16 width;
            u16 height;
            s8 sprite_x_offset;
            s8 sprite_y_offset;
            u8 palette;
            u8 shape;
        };
        Item(const Scene &scene, item_info &info, VramSurface &image);
        Item(const Scene &scene, item_info &info);
        ~Item() override { delete sprite; };
        void set_center_position(s16 x, s16 y);
        void update() override;
        void draw() override;
        virtual void start_drag(FIXED &weight);
        virtual void start_collect(SpriteRegular &collect_effect_sprite, u8 &target_x, u8 &target_y);
        virtual void complete_collect();
        virtual void on_exploded();
        const CollisionZone& get_collision_zone() const { return collision_zone; }
        const item_info &info;
    protected:
        virtual void set_sprite_position(s16 x, s16 y);
        CollisionZone collision_zone;
        SpriteRegular *sprite;
};

class Pig : public Item {
    public:
        Pig(const Scene &scene, item_info &info, bool has_diamond);
        ~Pig() override { delete sprite; }
        void set_move(bool face_left, u16 move_timer);
        void update() override;
        void draw() override;
        void start_drag(FIXED &weight) override;
    protected:
        void set_sprite_position(s16 x, s16 y) override;
    private:
        AnimSpriteV2 *sprite;
        FIXED move_speed;
        FIXED move_accumulated = 0;
        u16 move_timer;
        u16 move_timer_max;
        bool has_diamond = false;
        bool face_left = false;
        bool dragged = false;

        static constexpr FIXED max_move_speed = 0.6 * FIX_SCALEF;
};

class TNT : public Item {
    public:
        TNT(const Scene &scene, item_info &info, VramSurface &image, VramSurface &explode_image);
        ~TNT() override { delete explosion_sprite; }
        void update() override;
        void draw() override;
        void start_drag(FIXED &weight) override;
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

#endif