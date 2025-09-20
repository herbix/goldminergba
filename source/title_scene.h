#ifndef _TITLE_SCENE_H_
#define _TITLE_SCENE_H_

#include "infra/object.h"
#include "infra/util_object.h"
#include "infra/vram_bg.h"

class TitleScene : public Scene {
    public:
        TitleScene();
        void enter() override;
        void exit() override;
        void update() override;
    private:
        VramRegularBg title_bg;
        TimerSet timer_set;
        bool exiting_title = false;
};

#endif