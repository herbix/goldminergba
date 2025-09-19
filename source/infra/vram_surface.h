#ifndef _INFRA_VRAM_SURFACE_H
#define _INFRA_VRAM_SURFACE_H

#include <tonc.h>
#include "bin_data.h"

class VramManager;

class VramSurface {
    public:
        static const u32 TILE_SIZE = 8;
        virtual void clear() = 0;
        virtual void clear(s16 x, s16 y, u16 w, u16 h) = 0;
        virtual void fill(s16 x, s16 y, u16 w, u16 h, u8 color_in_palette) = 0;
        virtual void draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h, bool transparent = false) = 0;
        virtual void draw_tile_set(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_x, s16 dst_tile_y, u16 tile_width, u16 tile_height) = 0;
        void draw_tile_set(const TileSetData &tile_set, u16 src_tile_index = 0) { draw_tile_set(tile_set, src_tile_index, 0, 0, tile_set.data.tile_num, 1); }
        virtual u16 draw_text(const FontData &font, const char *str, s16 x, s16 y, u8 color_in_palette, bool transparent = false) = 0;
        virtual ~VramSurface();
        const u8 char_block_id;
        const u8 tile_width;
        const u8 tile_height;
        const bool bpp8;
        void* const base_ptr;
        const u16 base_index;
    private:
        VramSurface(const VramSurface&) = delete;
        VramSurface& operator=(const VramSurface&) = delete;
    protected:
        VramSurface(VramManager& mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size, const u16 base_index, const bool bpp8);
        VramManager& manager;
        const u32 size;

};

class VramSurface4Bpp final : public VramSurface {
    public:
        VramSurface4Bpp(VramManager &mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size);
        void clear() override;
        void clear(s16 x, s16 y, u16 w, u16 h) override;
        void fill(s16 x, s16 y, u16 w, u16 h, u8 color_in_palette) override;
        void draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h, bool transparent = false) override;
        void draw_tile_set(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_x, s16 dst_tile_y, u16 tile_width, u16 tile_height) override;
        u16 draw_text(const FontData &font, const char *str, s16 x, s16 y, u8 color_in_palette, bool transparent = false) override;
    private:
        void draw_image_overwrite(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void draw_image_transparent(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void draw_char_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height, u8 color, bool transparent);
        void draw_tile_set_row(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_index, u16 num_tiles);
};

class VramSurface8Bpp : public VramSurface {
    public:
        VramSurface8Bpp(VramManager &mgr, const u8 char_block_id, const u8 tile_width, const u8 tile_height, void *base_ptr, const u32 size);
        void clear() override;
        void clear(s16 x, s16 y, u16 w, u16 h) override;
        void fill(s16 x, s16 y, u16 w, u16 h, u8 color_in_palette) override;
        void draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h, bool transparent = false) override;
        void draw_tile_set(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_x, s16 dst_tile_y, u16 tile_width, u16 tile_height) override;
        u16 draw_text(const FontData &font, const char *str, s16 x, s16 y, u8 color_in_palette, bool transparent = false) override;
    private:
        void draw_image_overwrite(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void draw_image_transparent(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 w, u16 h);
        void draw_char_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height, u8 color, bool transparent);
        void draw_tile_set_row(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_index, u16 num_tiles);
};

#endif