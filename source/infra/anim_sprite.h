#ifndef _INFRA_ANIM_SPRITE_H_
#define _INFRA_ANIM_SPRITE_H_

#include "vram_sprite.h"
#include "object.h"
#include "bin_data.h"
#include <vector>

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

class AnimSpriteV2SurfaceShared;

class AnimSpriteV2 : public AnimSpriteBase {
    public:
        AnimSpriteV2(const Scene &scene, const AnimDataV2 &anim_data, std::vector<u8> palettes, const bool dynamic = false);
        void set_layer_visible(u16 layer, bool visible) override;
    private:
        AnimSpriteV2(const Scene &scene, const AnimDataV2 &anim_data);
        void set_frame_image(u16 frame, bool force_redraw = false) override;
        void set_sprites_position() override;
    protected:
        const AnimDataV2 anim_data;

        friend class AnimSpriteV2SurfaceShared;
};

class AnimSpriteV2SurfaceShared : public AnimSpriteV2 {
    public:
        AnimSpriteV2SurfaceShared(const Scene &scene, const AnimDataV2 &anim_data, std::vector<u8> palettes, std::vector<VramSurface*> anim_surfaces, const bool dynamic = false);
    private:
        void set_frame_image(u16 frame, bool force_redraw = false) override;
        const std::vector<VramSurface*> anim_surfaces;
};

#endif