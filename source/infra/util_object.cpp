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

void TimerSet::update() {
    for (auto it = timers.begin(); it != timers.end(); ) {
        it->duration--;
        if (it->on_update) {
            it->on_update(it->duration, it->max_duration);
        }
        if (it->duration == 0) {
            if (it->on_timeout) {
                it->on_timeout();
            }
            if (it->on_end) {
                it->on_end();
            }
            it = timers.erase(it);
        } else {
            ++it;
        }
    }
}

TimerSet::Timer& TimerSet::add_timer(
    u16 duration,
    std::function<void(u16 duration, u16 max_duration)> on_update,
    std::function<void()> on_timeout,
    std::function<void()> on_end) {
    timers.push_back({
        .duration = duration,
        .max_duration = duration,
        .on_update = on_update,
        .on_timeout = on_timeout,
        .on_end = on_end,
    });
    return timers.back();
}

bool TimerSet::remove_timer(Timer &timer) {
    for (auto it = timers.begin(); it != timers.end(); ++it) {
        if (&(*it) == &timer) {
            timers.erase(it);
            return true;
        }
    }
    return false;
}

void TimerSet::exit() {
    for (auto &timer : timers) {
        if (timer.on_end) {
            timer.on_end();
        }
    }
    timers.clear();
}

TimerSet::Timer& TimerSet::Timer::then(
    u16 duration,
    std::function<void(u16 duration, u16 max_duration)> on_update,
    std::function<void()> on_timeout,
    std::function<void()> on_end) {
    auto old_on_timeout = this->on_timeout;
    auto old_on_end = this->on_end;

    if (on_end != nullptr && old_on_end != nullptr) {
        this->on_end = [old_on_end, on_end]() {
            if (old_on_end) {
                old_on_end();
            }
            if (on_end) {
                on_end();
            }
        };
    } else {
        this->on_end = on_end != nullptr ? on_end : old_on_end;
    }

    if (duration == 0) {
        if (on_timeout != nullptr && old_on_timeout != nullptr) {
            this->on_timeout = [old_on_timeout, on_timeout]() {
                if (old_on_timeout) {
                    old_on_timeout();
                }
                if (on_timeout) {
                    on_timeout();
                }
            };
        } else {
            this->on_timeout = on_timeout != nullptr ? on_timeout : old_on_timeout;
        }
        return *this;
    }

    this->duration += duration;
    this->max_duration += duration;
    auto old_on_update = this->on_update;
    this->on_update = [old_on_update, old_on_timeout, on_update, duration](u16 d, u16 md) {
        if (d >= duration) {
            if (old_on_update) {
                old_on_update(d - duration, md - duration);
            }
            if (d == duration && old_on_timeout) {
                old_on_timeout();
            }
        } else {
            if (on_update) {
                on_update(d, duration);
            }
        }
    };
    this->on_timeout = on_timeout;
    return *this;
}