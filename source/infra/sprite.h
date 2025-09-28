#ifndef _INFRA_SPRITE_H_
#define _INFRA_SPRITE_H_

#include "vram_sprite.h"
#include "object.h"
#include "bin_data.h"
#include "anim_sprite.h"
#include <vector>

struct sprite_size_info {
    u16 size;
    u16 shape;
    u8 tile_width;
    u8 tile_height;
};

struct sprite_size_info get_sprite_size_info(u16 width, u16 height);

class SpriteBase : public Object {
    public:
        SpriteBase(u16 width, u16 height, u8 palette);
        SpriteBase(VramSurface &surface, u8 palette);
        ~SpriteBase() override;
        void set_position(s16 x, s16 y) { this->x = x; this->y = y; }
        void set_priority(u8 priority) { this->priority = priority; }
        void set_visible(bool visible) { this->visible = visible; }
        void set_palette(u8 palette) { this->palette = palette; }
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h);
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h);
        void set_image_tile_set(const TileSetData &tile_set, u16 src_tile_index, u16 tile_width, u16 tile_height);
        virtual void set_surface(VramSurface &surface) = 0;
        void update() override {};
        VramSurface &get_surface() { return *surface; }
        u16 get_width() const { return surface->tile_width * VramSurface::TILE_SIZE; }
        u16 get_height() const { return surface->tile_height * VramSurface::TILE_SIZE; }
        s16 get_x() const { return x; }
        s16 get_y() const { return y; }
    protected:
        VramSurface *surface;
        s16 x, y;
        u8 palette;
        u8 priority;
        bool visible;
        const bool shared_surface;
};

class SpriteRegularBase : public SpriteBase {
    public:
        SpriteRegularBase(u16 width, u16 height, u8 palette);
        SpriteRegularBase(VramSurface &surface, u8 palette);
        void set_flip(bool flip_x, bool flip_y) { this->flip_x = flip_x; this->flip_y = flip_y; }
    protected:
        bool flip_x, flip_y;
};

class SpriteRegular : public SpriteRegularBase {
    public:
        SpriteRegular(u16 width, u16 height, u8 palette);
        SpriteRegular(VramSurface &surface, u8 palette);
        ~SpriteRegular() override;
        void set_surface(VramSurface &surface) override;
        void draw() override;
        VramSpriteRegular& get_vram_sprite() { return sprite; }
    private:
        VramSpriteRegular sprite;
};

class SpriteRegularDynamic : public SpriteRegularBase {
    public:
        SpriteRegularDynamic(u16 width, u16 height, u8 palette);
        SpriteRegularDynamic(VramSurface &surface, u8 palette);
        void set_surface(VramSurface &surface) override;
        void draw() override;
    private:
        u16 size;
        u16 shape;
};

class SpriteAffineBase : public SpriteBase {
    public:
        SpriteAffineBase(u16 width, u16 height, u8 palette);
        SpriteAffineBase(VramSurface &surface, u8 palette);
        void set_affine_matrix(Matrix22 &matrix) { affine_matrix = matrix; }
        void set_center_position(s16 x, s16 y) {
            set_position(x - surface->tile_width * VramSurface::TILE_SIZE / 2, y - surface->tile_height * VramSurface::TILE_SIZE / 2);
        }
    protected:
        Matrix22 affine_matrix;
};

class SpriteAffine : public SpriteAffineBase {
    public:
        SpriteAffine(u16 width, u16 height, u8 palette, ObjAffine affine = nullptr);
        SpriteAffine(VramSurface &surface, u8 palette, ObjAffine affine = nullptr);
        void set_surface(VramSurface &surface) override;
        ~SpriteAffine() override;
        void draw() override;
        VramSpriteAffine& get_vram_sprite() { return sprite; }
    private:
        VramSpriteAffine sprite;
};

class SpriteAffineDynamic : public SpriteAffineBase {
    public:
        SpriteAffineDynamic(u16 width, u16 height, u8 palette, ObjAffine affine = nullptr);
        SpriteAffineDynamic(VramSurface &surface, u8 palette, ObjAffine affine = nullptr);
        void set_surface(VramSurface &surface) override;
        void draw() override;
    private:
        u16 size;
        u16 shape;
        ObjAffine allocated_affine;
};

#endif