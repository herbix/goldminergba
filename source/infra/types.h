#ifndef _INFRA_TYPES_H_
#define _INFRA_TYPES_H_

#include <tonc.h>

typedef struct {
	const u16 width;
	const u16 height;
	const u16 data[];
} tilemap_data;

INLINE const tilemap_data& to_tilemap_data(const uint8_t *data) {
	return *(const tilemap_data*)data;
}

#endif