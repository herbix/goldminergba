#include <tonc.h>
#include "bg1_png_bin.h"
#include "miner_anim_bin.h"
#include "palette_bin.h"
#include "infra/core.h"

int main(void) {
    irq_init(NULL);
    irq_enable(II_VBLANK);

    ImageData bg1(bg1_png_bin);
    AnimData anim(miner_anim_bin);
    PaletteData palette(palette_bin, palette_bin_size);

    nocash_printf("Background width: %u, height: %u\n", bg1.data.width, bg1.data.height);
    nocash_printf("Anim width: %u, height: %u\n", anim.img_data.data.width, anim.img_data.data.height);
    nocash_printf("Palette num_palettes: %u\n", palette.num_palettes);

    while (true) {
        VBlankIntrWait();

    }
}