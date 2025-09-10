#ifndef _INFRA_UTIL_OBJECT_H_
#define _INFRA_UTIL_OBJECT_H_

#include "object.h"
#include <tonc.h>
#include <functional>
#include <list>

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

class TimerSet : public Object {
    public:
        struct Timer {
            u16 duration;
            u16 max_duration;
            std::function<void(u16 duration, u16 max_duration)> on_update;
            std::function<void()> on_timeout;
            std::function<void()> on_end;
            Timer& then(u16 duration,
                std::function<void(u16 duration, u16 max_duration)> on_update = nullptr,
                std::function<void()> on_timeout = nullptr,
                std::function<void()> on_end = nullptr);
        };
        TimerSet(const Scene &scene) : Object(scene) {}
        void update() override;
        void draw() override {}
        void exit() override;
        Timer& add_timer(u16 duration,
            std::function<void(u16 duration, u16 max_duration)> on_update = nullptr,
            std::function<void()> on_timeout = nullptr,
            std::function<void()> on_end = nullptr);
        bool remove_timer(Timer &timer);
    private:
        std::list<Timer> timers;
};

#endif