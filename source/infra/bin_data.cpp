#include "bin_data.h"

ImageData::ImageData(const uint8_t *data)
    : data(*(struct image_data*)data) {
}

TileSetData::TileSetData(const uint8_t *data)
    : data(*(struct tile_set_data*)data) {
}

TileMapData::TileMapData(const uint8_t *data)
    : data(*(struct tile_map_data*)data) {
}

AnimData::AnimData(const uint8_t *data)
    : data(*(struct anim_data*)data),
      layers((struct anim_layer_data*)(data = data + sizeof(struct anim_data))),
      layer_frames((const struct anim_layer_frame_data*)(data = data + sizeof(struct anim_layer_data) * this->data.layer_num)),
      img_frames((const struct anim_img_frame_data*)(data = data + sizeof(struct anim_layer_frame_data) * this->data.layer_num * this->data.frame_num)),
      img_data((uint8_t*)(((u32)data + sizeof(struct anim_img_frame_data) * this->data.img_num + 3) / 4 * 4)) {
}

AnimDataV2::AnimDataV2(const uint8_t *data)
    : data(*(struct anim_data*)data),
      layers((struct anim_layer_data*)(data = data + sizeof(struct anim_data))),
      layer_frames((const struct anim_layer_frame_data*)(data = data + sizeof(struct anim_layer_data) * this->data.layer_num)),
      img_frames((const struct anim_img_frame_data*)(data = data + sizeof(struct anim_layer_frame_data) * this->data.layer_num * this->data.frame_num)),
      tile_set_data((uint8_t*)(((u32)data + sizeof(struct anim_img_frame_data) * this->data.img_num + 3) / 4 * 4)) {
}

PaletteData::PaletteData(const uint8_t *data, const u32 size)
    : palette(*(const COLOR(*)[][16])data),
      num_palettes(size / sizeof(COLOR) / 16) {
}

void PaletteData::set_bg_palette(const u8 data_index, const u8 palette_index) {
    // 2 * 16 = 32 bytes per palette
	CpuFastSet(palette[data_index], pal_bg_mem + 16 * palette_index, (32 / 4) | CS_CPY32);
}

void PaletteData::set_obj_palette(const u8 data_index, const u8 palette_index) {
    // 2 * 16 = 32 bytes per palette
	CpuFastSet(palette[data_index], pal_obj_mem + 16 * palette_index, (32 / 4) | CS_CPY32);
}

FontData::FontData(const uint8_t *data)
    : data(*(struct font_data*)data), image_data(data + sizeof(struct font_data)) {
}

SoundData::SoundData(const uint8_t *data, const u32 size)
    : data((void*)data), size(size) {
}

MusicData::MusicData(const uint8_t *data, const u32 size)
    : data((void*)data), size(size) {
}
