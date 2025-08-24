#ifndef _INFRA_SPRITE_H_
#define _INFRA_SPRITE_H_

#include "vram_sprite.h"
#include "object.h"
#include "bindata.h"
#include <vector>

struct sprite_size_info {
    u16 size;
    u16 shape;
    u8 tile_width;
    u8 tile_height;
};

struct sprite_size_info get_sprite_size_info(u16 width, u16 height);

class Sprite : public Object {
    public:
        static bool keep_vram_sprites;
        Sprite(const Scene &scene, u16 width, u16 height, u8 palette);
        Sprite(const Scene &scene, VramSurface &surface, u8 palette);
        ~Sprite() override;
        void set_position(s16 x, s16 y);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h);
        void set_flip(bool flip_x, bool flip_y);
        void draw() override;
        void update() override {};
        VramSurface &get_surface() { return *surface; }
        u16 get_width() const { return surface->tile_width * VramSurface::TILE_SIZE; }
        u16 get_height() const { return surface->tile_height * VramSurface::TILE_SIZE; }
        s16 get_x() const { return x; }
        s16 get_y() const { return y; }
        union sprite_or_size {
            VramSpriteRegular sprite;
            struct { u16 size, shape; } size;
        };
    private:
        VramSurface *surface;
        sprite_or_size sprite;
        s16 x, y;
        u8 palette;
        u8 priority;
        bool visible = false;
        bool flip_x = false;
        bool flip_y = false;
    public:
        const bool shared_surface;
};

class AffineSprite : public Object {
    public:
        AffineSprite(const Scene &scene, u16 width, u16 height, u8 palette, OBJ_AFFINE *affine_matrix = nullptr);
        AffineSprite(const Scene &scene, VramSurface &surface, u8 palette, OBJ_AFFINE *affine_matrix = nullptr);
        ~AffineSprite() override;
        void set_position(s16 x, s16 y);
        void set_center_position(s16 x, s16 y);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h);
        void set_affine_matrix(AffineMatrix &matrix);
        void draw() override;
        void update() override {};
        VramSurface &get_surface() { return *surface; }
        u16 get_width() const { return surface->tile_width * VramSurface::TILE_SIZE; }
        u16 get_height() const { return surface->tile_height * VramSurface::TILE_SIZE; }
        s16 get_x() const { return x; }
        s16 get_y() const { return y; }
        union sprite_or_size {
            VramSpriteAffine sprite;
            struct { u16 size, shape; OBJ_AFFINE *allocated_affine_matrix; } size;
        };
    private:
        VramSurface *surface;
        AffineMatrix affine_matrix;
        sprite_or_size sprite;
        s16 x, y;
        u8 palette;
        u8 priority;
        bool visible = false;
    public:
        const bool shared_surface;
};

class AnimSprite : public Container {
    public:
        AnimSprite(const Scene &scene, const AnimData &anim_data, std::vector<u8> palettes);
        ~AnimSprite() override;
        void set_position(s16 x, s16 y);
        void set_frame(u16 frame, bool force_redraw = false);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_flip(bool flip_x, bool flip_y);
        void set_layer_visible(u16 layer, bool visible);
        u16 get_frame() const { return frame; }
        s16 get_x() const { return x; }
        s16 get_y() const { return y; }
    private:
        void set_sprites_position();
        const AnimData anim_data;
        s16 x, y;
        u16 frame;
        bool flip_x = false;
        bool flip_y = false;
};

#endif