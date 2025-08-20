#include "util_object.h"

FadeController::FadeController(const Scene &scene)
    : Object(scene), fade_timer(0), fade_timer_max(0), state(FADE_NONE) {
}

void FadeController::fade_in(u8 timer) {
    REG_BLDCNT = BLD_ALL | BLD_BLACK;
    REG_BLDY = 16;
    fade_timer = 0;
    fade_timer_max = timer;
    state = FADE_IN;
}

void FadeController::fade_out(u8 timer) {
    REG_BLDCNT = BLD_ALL | BLD_BLACK;
    REG_BLDY = 0;
    fade_timer = 0;
    fade_timer_max = timer;
    state = FADE_OUT;
}

void FadeController::reset() {
    REG_BLDCNT = BLD_OFF;
    REG_BLDY = 0;
    state = FADE_NONE;
}

void FadeController::update() {
    if (state == FADE_NONE) {
        return;
    }

    fade_timer++;
    if (state == FADE_IN) {
        REG_BLDY = 16 - (fade_timer * 16 / fade_timer_max);
    } else if (state == FADE_OUT) {
        REG_BLDY = fade_timer * 16 / fade_timer_max;
    }
    
    if (fade_timer >= fade_timer_max) {
        REG_BLDCNT = BLD_OFF;
        REG_BLDY = 0;
        state = FADE_NONE;
    }
}