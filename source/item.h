#ifndef _ITEM_H_
#define _ITEM_H_

#include "infra/object.h"
#include "infra/sprite.h"
#include <tonc.h>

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
        Item(const Scene &scene, u8 type, u16 price, FIXED weight, u16 diameter, s8 sprite_x_offset = 0, s8 sprite_y_offset = 0);
        Item(const Scene &scene, u8 type, u16 price, FIXED weight, u16 width, u16 height, s8 sprite_x_offset = 0, s8 sprite_y_offset = 0);
        ~Item() override { delete sprite; };
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &image, u8 palette);
        void update() override;
        void draw() override;
    protected:
        virtual void set_sprite_position(s16 x, s16 y);
        Sprite *sprite = nullptr;
        s16 center_x;
        s16 center_y;
        s8 sprite_x_offset;
        s8 sprite_y_offset;
        u8 shape;
        u8 type;
        FIXED weight;
        u16 price;
        u16 width;
        u16 height;
};

#endif