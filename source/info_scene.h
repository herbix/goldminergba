#ifndef _INFO_SCENE_H_
#define _INFO_SCENE_H_

#include "infra/object.h"
#include "infra/vram_bg.h"
#include "infra/util_object.h"

class InfoScene : public Scene {
    public:
        InfoScene();
        void enter() override;
        void exit() override;
        void draw() override;
        enum {
            START_GAME = 0,
            SUCCESS = 1,
            FAIL = 2,
        } mode;
    private:
        VramRegularBg info_bg;
        VramAffineBg board_bg;
        TimerSet timer_set;
};

#endif