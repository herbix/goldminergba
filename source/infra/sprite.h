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

class SpriteBase : public Object {
    public:
        SpriteBase(const Scene &scene, u16 width, u16 height, u8 palette);
        SpriteBase(const Scene &scene, VramSurface &surface, u8 palette);
        ~SpriteBase() override;
        void set_position(s16 x, s16 y);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h);
        void set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h);
        void set_image_tile_set(const TileSetData &tile_set, u16 src_tile_index, u16 tile_width, u16 tile_height);
        void set_palette(u8 palette);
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
        SpriteRegularBase(const Scene &scene, u16 width, u16 height, u8 palette);
        SpriteRegularBase(const Scene &scene, VramSurface &surface, u8 palette);
        void set_flip(bool flip_x, bool flip_y);
    protected:
        bool flip_x, flip_y;
};

class SpriteRegular : public SpriteRegularBase {
    public:
        SpriteRegular(const Scene &scene, u16 width, u16 height, u8 palette);
        SpriteRegular(const Scene &scene, VramSurface &surface, u8 palette);
        ~SpriteRegular() override;
        void set_surface(VramSurface &surface) override;
        void draw() override;
    private:
        VramSpriteRegular sprite;
};

class SpriteRegularDynamic : public SpriteRegularBase {
    public:
        SpriteRegularDynamic(const Scene &scene, u16 width, u16 height, u8 palette);
        SpriteRegularDynamic(const Scene &scene, VramSurface &surface, u8 palette);
        void set_surface(VramSurface &surface) override;
        void draw() override;
    private:
        u16 size;
        u16 shape;
};

class SpriteAffineBase : public SpriteBase {
    public:
        SpriteAffineBase(const Scene &scene, u16 width, u16 height, u8 palette);
        SpriteAffineBase(const Scene &scene, VramSurface &surface, u8 palette);
        void set_affine_matrix(AffineMatrix &matrix);
        void set_center_position(s16 x, s16 y);
    protected:
        AffineMatrix affine_matrix;
};

class SpriteAffine : public SpriteAffineBase {
    public:
        SpriteAffine(const Scene &scene, u16 width, u16 height, u8 palette, ObjAffine affine = nullptr);
        SpriteAffine(const Scene &scene, VramSurface &surface, u8 palette, ObjAffine affine = nullptr);
        void set_surface(VramSurface &surface) override;
        ~SpriteAffine() override;
        void draw() override;
    private:
        VramSpriteAffine sprite;
};

class SpriteAffineDynamic : public SpriteAffineBase {
    public:
        SpriteAffineDynamic(const Scene &scene, u16 width, u16 height, u8 palette, ObjAffine affine = nullptr);
        SpriteAffineDynamic(const Scene &scene, VramSurface &surface, u8 palette, ObjAffine affine = nullptr);
        void set_surface(VramSurface &surface) override;
        void draw() override;
    private:
        u16 size;
        u16 shape;
        ObjAffine allocated_affine;
};

class AnimSpriteBase : public Container {
    public:
        AnimSpriteBase(const Scene &scene);
        ~AnimSpriteBase() override;
        void set_frame(u16 frame);
        void set_position(s16 x, s16 y);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_flip(bool flip_x, bool flip_y);
        virtual void set_layer_visible(u16 layer, bool visible) = 0;
        void draw() override;
        u16 get_frame() const { return frame; }
        s16 get_x() const { return x; }
        s16 get_y() const { return y; }
    protected:
        virtual void set_frame_image(u16 frame, bool force_redraw = false) = 0;
        virtual void set_sprites_position() = 0;
        s16 x, y;
        u16 frame;
        u16 frame_image;
        bool flip_x = false;
        bool flip_y = false;
};

class AnimSprite : public AnimSpriteBase {
    public:
        AnimSprite(const Scene &scene, const AnimData &anim_data, std::vector<u8> palettes, const bool dynamic = false);
        void set_layer_visible(u16 layer, bool visible) override;
    private:
        void set_frame_image(u16 frame, bool force_redraw = false) override;
        void set_sprites_position() override;
        const AnimData anim_data;
};

class AnimSpriteV2 : public AnimSpriteBase {
    public:
        AnimSpriteV2(const Scene &scene, const AnimDataV2 &anim_data, std::vector<u8> palettes, const bool dynamic = false);
        void set_layer_visible(u16 layer, bool visible) override;
    private:
        void set_frame_image(u16 frame, bool force_redraw = false) override;
        void set_sprites_position() override;
        const AnimDataV2 anim_data;
};

#endif