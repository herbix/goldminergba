#include "vram_manager.h"

#define BITS_PER_PIXEL 8
#define BYTES_PER_TILE 64
#define BITS_MASK(l, w) (((1 << (w)) - 1) << (l))
#define PIXELS_PER_U32 (32 / BITS_PER_PIXEL)
#define U32S_PER_TILE (BYTES_PER_TILE / sizeof(u32))
#define PIXEL_MASK ((1 << BITS_PER_PIXEL) - 1)
#define U32S_PER_ROW (BYTES_PER_TILE / TILE_SIZE / sizeof(u32))

VramSurface8Bpp::VramSurface8Bpp(VramManager& mgr, const u8 char_block_id, const u8 width, const u8 height, void *base_ptr, const u32 size)
    : VramSurface(mgr, char_block_id, width, height, base_ptr, size, base_ptr != nullptr ? ((u32)base_ptr - (MEM_VRAM + char_block_id * CBB_SIZE)) / BYTES_PER_TILE : 0, true) {
}

void VramSurface8Bpp::clear() {
    clear(0, 0, tile_width * TILE_SIZE, tile_height * TILE_SIZE);
}

void VramSurface8Bpp::clear(s16 dx, s16 dy, u16 w, u16 h) {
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
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset * U32S_PER_ROW;
        
        if (char_block_row_size == 0) {
            u16 o = char_block_row_offset;
            if (o < 4) {
                char_block_row[0] = (char_block_row[0] & ~BITS_MASK(o * BITS_PER_PIXEL, (w < 4 - o ? w : 4 - o) * BITS_PER_PIXEL));
            }
            if (o + w > 4) {
                char_block_row[1] = (char_block_row[1] & ~BITS_MASK((4 > o ? 4 : o) * BITS_PER_PIXEL, (8 - o - w) * BITS_PER_PIXEL));
            }

        } else {
            u32 char_block_dword = *char_block_row;
            u32 mask = BITS_MASK(0, char_block_row_offset * BITS_PER_PIXEL);
            *char_block_row = char_block_dword & mask;

            char_block_row += U32S_PER_TILE;
            for (u16 i = 1; i < char_block_row_size; i++) {
                char_block_row[0] = 0;
                char_block_row[1] = 0;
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

void VramSurface8Bpp::fill(s16 dx, s16 dy, u16 w, u16 h, u8 color_in_palette) {
    if (base_ptr == nullptr) {
        return;
    }

    clamp_rect(dx, dy, w, h, tile_width * TILE_SIZE, tile_height * TILE_SIZE);
    if (w <= 0 || h <= 0) {
        return;
    }
    
    u32 color_full = color_in_palette & PIXEL_MASK;
    color_full |= color_full << 16;
    color_full |= color_full << 8;

    u32 *char_block = (u32*)base_ptr;

    u16 dx_tile = dx / TILE_SIZE;
    u16 char_block_row_offset = dx % TILE_SIZE;
    u16 char_block_row_size = (w + char_block_row_offset) / TILE_SIZE;

    for (u16 y = 0; y < h; y++) {
        u16 cdy = dy + y;
        u16 cdy_tile = cdy / TILE_SIZE, cdy_offset = cdy % TILE_SIZE;

        u16 tile = dx_tile + (cdy_tile * tile_width);
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset * U32S_PER_ROW;
        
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

void VramSurface8Bpp::draw_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height, bool transparent) {
    if (base_ptr == nullptr || img.data.bpp8 != bpp8) {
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
    } else {
        draw_image_overwrite(img, sx, sy, dx, dy, width, height);
    }
}

void VramSurface8Bpp::draw_image_overwrite(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height) {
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
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset * U32S_PER_ROW;
        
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

void VramSurface8Bpp::draw_image_transparent(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height) {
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
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset * U32S_PER_ROW;

        u32 char_block_dword = *char_block_row;
        u32 img_data_dword = *img_data_row;
        u8 char_block_bit_offset = char_block_row_offset * BITS_PER_PIXEL;
        u8 img_data_bit_offset = img_data_row_offset * BITS_PER_PIXEL;

        for (u16 x = 0; x < width; x++) {
            u32 img_data = (img_data_dword >> img_data_bit_offset) & PIXEL_MASK;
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

void VramSurface8Bpp::draw_tile_set(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_x, s16 dst_tile_y, u16 tile_width, u16 tile_height) {
    if (base_ptr == nullptr || tile_set.data.bpp8 != bpp8) {
        return;
    }

    s16 dst_tile_index = dst_tile_x + dst_tile_y * tile_width;
    if (tile_width == this->tile_width || tile_height == 1) {
        draw_tile_set_row(tile_set, src_tile_index, dst_tile_index, tile_height * tile_width);
        return;
    }
    
    for (u16 y = 0; y < tile_height; y++) {
        draw_tile_set_row(tile_set, src_tile_index, dst_tile_index, tile_width);
        src_tile_index += tile_width;
        dst_tile_index += this->tile_width;
    }
}

void VramSurface8Bpp::draw_tile_set_row(const TileSetData &tile_set, u16 src_tile_index, s16 dst_tile_index, u16 num_tiles) {
    if (dst_tile_index < 0) {
        src_tile_index -= dst_tile_index;
        if (num_tiles <= (u16)-dst_tile_index) {
            return;
        }
        num_tiles += dst_tile_index;
        dst_tile_index = 0;
    }

    if (src_tile_index >= tile_set.data.tile_num) {
        return;
    }

    if (src_tile_index + num_tiles > tile_set.data.tile_num) {
        num_tiles = tile_set.data.tile_num - src_tile_index;
    }

    dma3_cpy(
        &(((u8*)base_ptr)[dst_tile_index * BYTES_PER_TILE]),
        &tile_set.data.data[src_tile_index * BYTES_PER_TILE],
        num_tiles * BYTES_PER_TILE);
}

u16 VramSurface8Bpp::draw_text(const FontData &font, const char *str, s16 x, s16 y, u8 color_in_palette, bool transparent) {
    if (base_ptr == nullptr || font.image_data.data.bpp8 != bpp8) {
        return 0;
    }

    u16 text_width = 0;
    u8 char_height = font.data.char_height;
    s8 c;
    u16 char_each_row = font.image_data.data.width / font.data.char_width;
    while ((c = *str) != '\0') {
        str++;
        s16 img_char_index = c - font.data.char_start;
        if (img_char_index < 0 || img_char_index >= font.data.char_count) {
            continue;
        }

        u8 char_width = font.data.char_widths[c];
        if (char_width == 0) {
            continue;
        }

        u16 img_x = (img_char_index % char_each_row) * font.data.char_width;
        u16 img_y = (img_char_index / char_each_row) * char_height;

        draw_char_image(font.image_data, img_x, img_y, x, y, char_width, char_height, color_in_palette, transparent);
        x += char_width + 1;
        text_width += char_width + 1;
    }

    return text_width == 0 ? 0 : text_width - 1;
}

void VramSurface8Bpp::draw_char_image(const ImageData &img, s16 sx, s16 sy, s16 dx, s16 dy, u16 width, u16 height, u8 color, bool transparent) {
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
        u32 *char_block_row = char_block + (tile * U32S_PER_TILE) + cdy_offset * U32S_PER_ROW;

        u32 char_block_dword = *char_block_row;
        u32 img_data_dword = *img_data_row;
        u8 char_block_bit_offset = char_block_row_offset * BITS_PER_PIXEL;
        u8 img_data_bit_offset = img_data_row_offset * BITS_PER_PIXEL;

        for (u16 x = 0; x < width; x++) {
            u32 img_data = (img_data_dword >> img_data_bit_offset) & PIXEL_MASK;
            if (!transparent || img_data != 0) {
                u32 mask = BITS_MASK(char_block_bit_offset, BITS_PER_PIXEL);
                char_block_dword = (char_block_dword & ~mask) | (((img_data == 0 ? 0 : color) << char_block_bit_offset) & mask);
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