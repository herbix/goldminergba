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
        virtual void collect();
        const CollisionZone& get_collision_zone() const { return collision_zone; }
        const item_info &info;
    protected:
        virtual void set_sprite_position(s16 x, s16 y);
        CollisionZone collision_zone;
        Sprite *sprite;
};

#endif