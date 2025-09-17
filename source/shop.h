#ifndef _SHOP_H_
#define _SHOP_H_

#include "common.h"
#include "infra/object.h"
#include "infra/util_object.h"
#include "infra/vram_bg.h"

// shop
// dynamite condition: <5 ? always : none, price: [1, 300] + level * 2
// strength tonic condition: 2/5, price: [100, 400)
// lucky clover condition: 2/5, price: [1, level * 50] + level * 2
// rock collector's book condition: 3/5, price: [1, 150]
// bone collector's book condition: 3/5, price: [1, 150]
// diamond polish condition: 1/2, price: [1, level * 100] + 200

class ShopScene : public Scene {
    public:
        ShopScene();
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
    private:
        VramRegularBg shop_bg;
        VramRegularBg keeper_and_text;
        FadeController fade_controller;
        VramSurface *shop_bg_surface = nullptr;
        std::vector<VramSurface*> shop_item_surfaces;
        VramSurface *help_text_surface = nullptr;
        VramSurface *item_desc_surface = nullptr;
};

#endif