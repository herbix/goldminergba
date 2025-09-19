#ifndef _INFO_SCENE_H_
#define _INFO_SCENE_H_

#include "infra/object.h"
#include "infra/vram_bg.h"

class InfoScene : public Scene {
    public:
        InfoScene();
        void enter() override;
        void exit() override;
    private:
        VramRegularBg info_bg;
        VramAffineBg board_bg;
};

#endif