#include <tonc.h>
#include "bg1_png_bin.h"
#include "infra/types.h"

int main(void) {
	irq_init(NULL);
	irq_enable(II_VBLANK);

    const img_data &bg1 = to_img_data(bg1_png_bin);

    printf("Background width: %u, height: %u\n", bg1.width, bg1.height);

    while (true) {
		VBlankIntrWait();

        
    }
}