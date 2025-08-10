#ifndef _INFRA_TYPES_H_
#define _INFRA_TYPES_H_

#include <tonc.h>

typedef struct {
	const u16 width;
	const u16 height;
	const u16 data[];
} tilemap_data;

typedef struct {
	const u16 bytes_per_row;
	const u16 width;
	const u16 height;
    const u16 padding;
	const u8 data[];
} img_data;

struct anim_layer_frame_data {
	const u16 img_index;
	const s16 x;
	const s16 y;
};

struct anim_img_frame_data {
	const u8 palette;
	const u8 x;
	const u8 y;
	const u8 width;
	const u8 height;
};

typedef struct {
	const u16 layer_num;
	const u16 frame_num;
	const u16 img_num;
	// const struct anim_layer_frame_data frames[layer_num][frame_num];
	// const struct anim_img_frame_data img_frames[img_num];
	// _align to 4 bytes
	// const struct img_data img;
} anim_data;

INLINE const tilemap_data& to_tilemap_data(const uint8_t *data) {
	return *(const tilemap_data*)data;
}

INLINE const img_data& to_img_data(const uint8_t *data) {
	return *(const img_data*)data;
}

INLINE const anim_data& to_anim_data(const uint8_t *data) {
	return *(const anim_data*)data;
}

#endif