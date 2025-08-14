#include "vram_manager.h"

#define BITS_PER_PIXEL 4
#define BYTES_PER_TILE 32
#define BITS_MASK(l, w) (((1 << (w)) - 1) << (l))
#define PIXELS_PER_U32 (32 / BITS_PER_PIXEL)
#define U32S_PER_TILE (BYTES_PER_TILE / sizeof(u32))

VramSurface4Bpp::VramSurface4Bpp(VramManager& mgr, const u8 char_block_id, const u8 width, const u8 height, void *base_ptr, const u32 size)
    : VramSurface(mgr, char_block_id, width, height, base_ptr, size, base_ptr != nullptr ? ((u32)base_ptr - (MEM_VRAM + char_block_id * CBB_SIZE)) / BYTES_PER_TILE : 0, false) {
}

static void clamp_rect(s16 &x, s16 &y, u16 &w, u16 &h, u16 max_width, u16 max_height) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > max_width) { w = max_width - x; }
    if (y + h > max_height) { h = max_height - y; }
}

void VramSurface4Bpp::clear(s16 dx, s16 dy, u16 w, u16 h) {
    if (base_ptr == nullptr) {
        return;
    }

    clamp_rect(dx, dy, w, h, tile_width * TILE_SIZE, tile_height * TILE_SIZE);
    if (w <= 0 || h <= 0) {
        return;
    }

    u32 *char_block = (u32*)base_ptr;

    u16 dx_tile = dx / TILE_SIZE;
    u16 char_block_row_offset = dx % TILE_SIZE;
    u16 char_block_row_size = (w + char_block_row_offset) / TILE_SIZE;

    for (u16 y = 0; y < h; y++) {
        u16 cdy = dy + y;
        u16 cdy_tile = cdy / TILE_SIZE, cdy_offset = cdy % TILE_SIZE;

        u16 tile = dx_tile + (cdy_tile * tile_width);
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset;
        
        if (char_block_row_size == 0) {
            u32 char_block_dword = *char_block_row;
            *char_block_row = (char_block_dword & ~BITS_MASK(char_block_row_offset * BITS_PER_PIXEL, w * BITS_PER_PIXEL));

        } else {
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(0, char_block_row_offset * BITS_PER_PIXEL);
            *char_block_row = char_block_dword & mask;

            char_block_row += U32S_PER_TILE;
            for (u16 i = 1; i < char_block_row_size; i++) {
                *char_block_row = 0;
                char_block_row += U32S_PER_TILE;
            }

            u16 remaining = w + char_block_row_offset - TILE_SIZE * char_block_row_size;
            if (remaining > 0) {
                char_block_dword = *char_block_row;
                mask = BITS_MASK(0, remaining * BITS_PER_PIXEL);
                *char_block_row = char_block_dword & ~mask;
            }
        }
    }
}

void VramSurface4Bpp::fill(s16 dx, s16 dy, u16 w, u16 h, u8 color_in_palette) {
    if (base_ptr == nullptr) {
        return;
    }

    clamp_rect(dx, dy, w, h, tile_width * TILE_SIZE, tile_height * TILE_SIZE);
    if (w <= 0 || h <= 0) {
        return;
    }
    
    u32 color_full = color_in_palette & 0xF;
    color_full |= color_full << 16;
    color_full |= color_full << 8;
    color_full |= color_full << 4;

    u32 *char_block = (u32*)base_ptr;

    u16 dx_tile = dx / TILE_SIZE;
    u16 char_block_row_offset = dx % TILE_SIZE;
    u16 char_block_row_size = (w + char_block_row_offset) / TILE_SIZE;

    for (u16 y = 0; y < h; y++) {
        u16 cdy = dy + y;
        u16 cdy_tile = cdy / TILE_SIZE, cdy_offset = cdy % TILE_SIZE;

        u16 tile = dx_tile + (cdy_tile * tile_width);
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset;
        
        if (char_block_row_size == 0) {
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(char_block_row_offset * BITS_PER_PIXEL, w * BITS_PER_PIXEL);
            *char_block_row = (char_block_dword & ~mask) | (color_full & mask);

        } else {
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(0, char_block_row_offset * BITS_PER_PIXEL);
            *char_block_row = (char_block_dword & mask) | (color_full & ~mask);

            char_block_row += U32S_PER_TILE;
            for (u16 i = 1; i < char_block_row_size; i++) {
                *char_block_row = color_full;
                char_block_row += U32S_PER_TILE;
            }

            u16 remaining = w + char_block_row_offset - TILE_SIZE * char_block_row_size;
            if (remaining > 0) {
                char_block_dword = *char_block_row;
                mask = BITS_MASK(0, remaining * BITS_PER_PIXEL);
                *char_block_row = (char_block_dword & ~mask) | (color_full & mask);
            }
        }
    }
}

void VramSurface4Bpp::draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height, bool transparent) {
    if (base_ptr == nullptr) {
        return;
    }

    s16 olddx = dx, olddy = dy;
    clamp_rect(dx, dy, width, height, tile_width * TILE_SIZE, tile_height * TILE_SIZE);
    if (width <= 0 || height <= 0) {
        return;
    }

    sx += dx - olddx;
    sy += dy - olddy;
    clamp_rect(sx, sy, width, height, img.data.width, img.data.height);
    if (width <= 0 || height <= 0) {
        return;
    }

    if (transparent) {
        draw_image_transparent(img, sx, sy, dx, dy, width, height);
        return;
    }

    u32 *char_block = (u32*)base_ptr;
    u32 *img_data = (u32*)img.data.data;

    u16 dx_tile = dx / TILE_SIZE;
    u16 img_data_row_offset = sx % PIXELS_PER_U32;
    u16 char_block_row_offset = dx % TILE_SIZE;
    u16 char_block_row_size = (width + char_block_row_offset) / TILE_SIZE;

    for (u16 y = 0; y < height; y++) {
        u16 csy = sy + y, cdy = dy + y;
        u16 cdy_tile = cdy / TILE_SIZE, cdy_offset = cdy % TILE_SIZE;

        u32 *img_data_row = img_data + (csy * img.data.bytes_per_row / sizeof(u32)) + (sx / PIXELS_PER_U32);

        u16 tile = dx_tile + (cdy_tile * tile_width);
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset;
        
        if (char_block_row_size == 0) {
            u32 char_block_dword = *char_block_row;
            u32 img_data_dword;
            if (img_data_row_offset <= char_block_row_offset || img_data_row_offset + width <= PIXELS_PER_U32) {
                img_data_dword = (*img_data_row & BITS_MASK(img_data_row_offset * BITS_PER_PIXEL, width * BITS_PER_PIXEL))
                    >> img_data_row_offset * BITS_PER_PIXEL << char_block_row_offset * BITS_PER_PIXEL;
            } else {
                img_data_dword = (img_data_row[0] >> img_data_row_offset * BITS_PER_PIXEL) | (img_data_row[1] << (PIXELS_PER_U32 - img_data_row_offset) * BITS_PER_PIXEL);
                img_data_dword = (img_data_dword & BITS_MASK(0, width * BITS_PER_PIXEL)) << char_block_row_offset * BITS_PER_PIXEL;
            }

            *char_block_row = (char_block_dword & ~BITS_MASK(char_block_row_offset * BITS_PER_PIXEL, width * BITS_PER_PIXEL)) | img_data_dword;

        } else if (img_data_row_offset <= char_block_row_offset) {
            u16 offset = (char_block_row_offset - img_data_row_offset) * BITS_PER_PIXEL;
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(0, char_block_row_offset * BITS_PER_PIXEL);
            *char_block_row = (char_block_dword & mask) | ((*img_data_row << offset) & ~mask);

            char_block_row += U32S_PER_TILE;
            for (u16 i = 1; i < char_block_row_size; i++) {
                *char_block_row = (img_data_row[0] >> (32 - offset)) | (img_data_row[1] << offset);
                img_data_row++;
                char_block_row += U32S_PER_TILE;
            }

            u16 remaining = width + char_block_row_offset - TILE_SIZE * char_block_row_size;
            if (remaining > 0) {
                char_block_dword = *char_block_row;
                u32 img_data_dword = (img_data_row[0] >> (32 - offset)) | (img_data_row[1] << offset);
                mask = BITS_MASK(0, remaining * BITS_PER_PIXEL);
                *char_block_row = (char_block_dword & ~mask) | (img_data_dword & mask);
            }

        } else {
            u16 offset = (img_data_row_offset - char_block_row_offset) * BITS_PER_PIXEL;
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(0, char_block_row_offset * BITS_PER_PIXEL);
            *char_block_row = (char_block_dword & mask) | (((img_data_row[0] >> offset) | (img_data_row[1] << (32 - offset))) & ~mask);

            img_data_row++;
            char_block_row += U32S_PER_TILE;
            for (u16 i = 1; i < char_block_row_size; i++) {
                *char_block_row = (img_data_row[0] >> offset) | (img_data_row[1] << (32 - offset));
                img_data_row++;
                char_block_row += U32S_PER_TILE;
            }

            u16 remaining = width + char_block_row_offset - TILE_SIZE * char_block_row_size;
            if (remaining > 0) {
                char_block_dword = *char_block_row;
                u32 img_data_dword = (img_data_row[0] >> offset) | (img_data_row[1] << (32 - offset));
                mask = BITS_MASK(0, remaining * BITS_PER_PIXEL);
                *char_block_row = (char_block_dword & ~mask) | (img_data_dword & mask);
            }
        }
    }
}

void VramSurface4Bpp::draw_image_transparent(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height) {
    u32 *char_block = (u32*)base_ptr;
    u32 *img_data = (u32*)img.data.data;

    u16 dx_tile = dx / TILE_SIZE;
    u16 img_data_row_offset = sx % PIXELS_PER_U32;
    u16 char_block_row_offset = dx % TILE_SIZE;

    for (u16 y = 0; y < height; y++) {
        u16 csy = sy + y, cdy = dy + y;
        u16 cdy_tile = cdy / TILE_SIZE, cdy_offset = cdy % TILE_SIZE;

        u32 *img_data_row = img_data + (csy * img.data.bytes_per_row / sizeof(u32)) + (sx / PIXELS_PER_U32);

        u16 tile = dx_tile + (cdy_tile * tile_width);
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset;

        u32 char_block_dword = *char_block_row;
        u32 img_data_dword = *img_data_row;
        u8 char_block_bit_offset = char_block_row_offset * BITS_PER_PIXEL;
        u8 img_data_bit_offset = img_data_row_offset * BITS_PER_PIXEL;

        for (u16 x = 0; x < width; x++) {
            u32 img_data = (img_data_dword >> img_data_bit_offset) & 0xF;
            if (img_data != 0) {
                u32 mask = BITS_MASK(char_block_bit_offset, BITS_PER_PIXEL);
                char_block_dword = (char_block_dword & ~mask) | ((img_data << char_block_bit_offset) & mask);
            }
            char_block_bit_offset += BITS_PER_PIXEL;
            if (char_block_bit_offset == 32) {
                *char_block_row = char_block_dword;
                char_block_row += U32S_PER_TILE;
                char_block_dword = *char_block_row;
                char_block_bit_offset = 0;
            }
            img_data_bit_offset += BITS_PER_PIXEL;
            if (img_data_bit_offset == 32) {
                img_data_row++;
                img_data_dword = *img_data_row;
                img_data_bit_offset = 0;
            }
        }

        *char_block_row = char_block_dword;
    }
}
