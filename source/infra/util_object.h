#ifndef _INFRA_UTIL_OBJECT_H_
#define _INFRA_UTIL_OBJECT_H_

#include "object.h"
#include <tonc.h>

class FadeController : public Object {
    public:
        FadeController(const Scene &scene);
        void update() override;
        void draw() override {};
        void fade_in(u8 timer);
        void fade_out(u8 timer);
        void reset();
    private:
        u8 fade_timer;
        u8 fade_timer_max;
        enum {
            FADE_NONE = 0,
            FADE_IN,
            FADE_OUT,
        } state;
};

#endif