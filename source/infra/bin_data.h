#ifndef _INFRA_BIN_DATA_H_
#define _INFRA_BIN_DATA_H_

#include <tonc.h>

class ImageData {
    public:
		struct image_data {
			const u16 bytes_per_row;
			const u16 width;
			const u16 height;
			const u16 bpp8 : 1;
			const u16 padding : 15;
			const u8 data[];
		};
        ImageData(const uint8_t *data);
        const struct image_data &data;
};

class TileSetData {
	public:
		struct tile_set_data {
			const u16 tile_num;
			const u16 bpp8 : 1;
			const u16 padding : 15;
			const u8 data[];
		};
		TileSetData(const uint8_t *data);
		const struct tile_set_data &data;
};

class TileMapData {
    public:
		struct tile_map_data {
			const u16 width;
			const u16 height;
			const u16 data[];
		};
        TileMapData(const uint8_t *data);
        const struct tile_map_data &data;
};

class AnimData {
    public:
		struct anim_layer_data {
			const u16 width;
			const u16 height;
			const u16 palette;
		};

		struct anim_layer_frame_data {
			const u16 img_index;
			const s16 x;
			const s16 y;
		};

		struct anim_img_frame_data {
			const u8 x;
			const u8 y;
			const u8 width;
			const u8 height;
		};

		struct anim_data {
			const u16 width;
			const u16 height;
			const u16 layer_num;
			const u16 frame_num;
			const u16 img_num;
			// const struct anim_layer_data layers[layer_num];
			// const struct anim_layer_frame_data frames[layer_num][frame_num];
			// const struct anim_img_frame_data img_frames[img_num];
			// _align to 4 bytes
			// const struct img_data img;
		};

        AnimData(const uint8_t *data);
        const struct anim_data &data;
		const struct anim_layer_data* const layers;
        const struct anim_layer_frame_data* const layer_frames;
        const struct anim_img_frame_data* const img_frames;
        const ImageData img_data;
		const anim_img_frame_data &get_img_frame(u16 layer, u16 frame) const {
			return img_frames[get_layer_frame(layer, frame).img_index];
		}
		const anim_layer_frame_data &get_layer_frame(u16 layer, u16 frame) const {
			return layer_frames[layer * data.frame_num + frame];
		}
};

class AnimDataV2 {
    public:
		struct anim_layer_data {
			const u16 width;
			const u16 height;
			const u16 palette;
		};

		struct anim_layer_frame_data {
			const u16 img_index;
			const s16 x;
			const s16 y;
		};

		struct anim_img_frame_data {
			const u16 tile_index;
			const u8 tile_width;
			const u8 tile_height;
		};

		struct anim_data {
			const u16 width;
			const u16 height;
			const u16 layer_num;
			const u16 frame_num;
			const u16 img_num;
			// const struct anim_layer_data layers[layer_num];
			// const struct anim_layer_frame_data frames[layer_num][frame_num];
			// const struct anim_img_frame_data img_frames[img_num];
			// _align to 4 bytes
			// const struct tile_set_data tile_set;
		};

        AnimDataV2(const uint8_t *data);
        const struct anim_data &data;
		const struct anim_layer_data* const layers;
        const struct anim_layer_frame_data* const layer_frames;
        const struct anim_img_frame_data* const img_frames;
        const TileSetData tile_set_data;
		const anim_img_frame_data &get_img_frame(u16 layer, u16 frame) const {
			return img_frames[get_layer_frame(layer, frame).img_index];
		}
		const anim_layer_frame_data &get_layer_frame(u16 layer, u16 frame) const {
			return layer_frames[layer * data.frame_num + frame];
		}
};

class PaletteData {
    public:
        PaletteData(const uint8_t *data, const u32 size);
		void set_bg_palette(const u8 data_index, const u8 palette_index);
		void set_obj_palette(const u8 data_index, const u8 palette_index);
        const COLOR (&palette)[][16];
        const u32 num_palettes;
};

class FontData {
	public:
		struct font_data {
			const u8 char_start;
			const u8 char_count;
			const u8 char_width;
			const u8 char_height;
			const u8 char_widths[128];
			// ImageData::image_data image;
		};
		FontData(const uint8_t *data);
		const struct font_data &data;
		const ImageData image_data;
};

class SoundData {
	public:
		SoundData(const uint8_t *data, const u32 size);
		const void *const data;
		const u32 size;
};

class MusicData {
	public:
		enum {
			SQR1 = 0,
			SQR2 = 1,
			WAVE = 2,
			NOISE = 3,
			STOP_SQR1 = 4,
			STOP_SQR2 = 5,
			STOP_WAVE = 6,
			STOP_NOISE = 7,
			WAIT = 8,
			SET_WAVE = 9,
			GOTO = 10,
		};
		struct music_command_data {
			const u8 length;
			const u8 type;
			const union {
				u16 time; // wait (time+1)/65536s
				s16 word_offset; // goto
				u16 wave_data[8]; // set_wave
				struct {
					u16 control;
					u16 freq;
					u16 sweep; // square 1 only
				} note;
			} param;
		};
		MusicData(const uint8_t *data, const u32 size);
		const void *const data;
		const u32 size;
};

#endif