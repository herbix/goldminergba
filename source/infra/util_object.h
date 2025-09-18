#ifndef _INFRA_UTIL_OBJECT_H_
#define _INFRA_UTIL_OBJECT_H_

#include "object.h"
#include "blend.h"
#include <tonc.h>
#include <functional>
#include <list>

class TimerSet : public Object {
    public:
        struct Timer {
            u16 duration;
            u16 max_duration;
            std::function<void(u16 duration, u16 max_duration)> on_update;
            std::function<void()> on_timeout;
            std::function<void()> on_end;
            bool is_draw_timer;
            Timer& then(u16 duration,
                std::function<void(u16 duration, u16 max_duration)> on_update = nullptr,
                std::function<void()> on_timeout = nullptr,
                std::function<void()> on_end = nullptr);
        };
        TimerSet(Scene &scene) : Object(scene) {}
        void update() override;
        void draw() override;
        void exit() override;
        Timer& add_timer(u16 duration,
            std::function<void(u16 duration, u16 max_duration)> on_update = nullptr,
            std::function<void()> on_timeout = nullptr,
            std::function<void()> on_end = nullptr,
            bool draw_timer = false);
        bool remove_timer(Timer &timer);
        Timer& fade_in_black(u16 duration, std::function<void()> on_end = nullptr) {
            return add_timer(duration, [](u16 d, u16 md) {
                blend_controller.blend_black(BLD_ALL, d * 16 / md);
            }, []() {
                blend_controller.blend_off();
            }, on_end, true);
        }
        Timer& fade_out_black(u16 duration, std::function<void()> on_end = nullptr) {
            return add_timer(duration, [](u16 d, u16 md) {
                blend_controller.blend_black(BLD_ALL, (md - d) * 16 / md);
            }, nullptr, on_end, true);
        }
    private:
        std::list<Timer> timers;
};

#endif