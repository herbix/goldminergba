#ifndef _INFRA_UTIL_OBJECT_H_
#define _INFRA_UTIL_OBJECT_H_

#include "object.h"
#include <tonc.h>
#include <functional>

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

class Timer : public Object {
    public:
        Timer(const Scene &scene);
        void update() override;
        void draw() override {};
        void start(u16 duration, std::function<void(Timer&)> on_update = nullptr, std::function<void(Timer&)> on_timeout = nullptr);
        void stop();
        u16 get_duration() const { return duration; }
    private:
        u16 duration;
        std::function<void(Timer&)> on_update;
        std::function<void(Timer&)> on_timeout;
};

#endif