#ifndef _SHOP_H_
#define _SHOP_H_

#include "common.h"
#include "infra/object.h"
#include "infra/util_object.h"
#include "infra/vram_bg.h"
#include "infra/sprite.h"

// shop
// dynamite condition: <5 ? always : none, price: [1, 300] + level * 2
// strength tonic condition: 2/5, price: [100, 400)
// lucky clover condition: 2/5, price: [1, level * 50] + level * 2
// rock collector's book condition: 3/5, price: [1, 150]
// bone collector's book condition: 3/5, price: [1, 150]
// diamond polish condition: 1/2, price: [1, level * 100] + 200

class ShopItem : public Object {
    public:
        ShopItem(Scene &scene, u8 item_type, VramSurface &surface, u16 x);
        void draw() override;
        void update() override;
        s16 get_center_x() const { return sprite.get_x() + (s16)sprite.get_width() / 2; }
        s16 get_center_y() const { return sprite.get_y() + (s16)sprite.get_height() / 2; }
        u16 get_price() const { return price; }
    private:
        SpriteRegular sprite;
        SpriteRegular price_sprite;
        u16 price;
    public:
        const u8 item_type;
};

class ShopItemSet : public Container {
    public:
        ShopItemSet(Scene &scene);
        void enter() override;
        void exit() override;
        void clear();
        ShopItem* operator[](u16 index) {
            if (index < objects.size()) {
                return static_cast<ShopItem*>(objects[index]);
            }
            return nullptr;
        }
        u16 size() const { return objects.size(); }
    private:
        void generate_shop_items();
        std::vector<VramSurface*> shop_item_surfaces;
};

class ShopScene : public Scene {
    public:
        ShopScene();
        void enter() override;
        void exit() override;
        void draw() override;
        void update() override;
    private:
        TimerSet::Timer* show_cursor_item_desc();
        bool buy_cursor_item();
        void exit_shop();
        VramRegularBg shop_bg;
        VramRegularBg keeper_and_text;
        ShopItemSet shop_item_set;
        TimerSet timer_set;
        TimerSet::Timer *display_desc_timer = nullptr;
        VramSurface *shop_bg_surface = nullptr;
        VramScreenBlockRegular *shop_bg_screen_block = nullptr;
        VramSurface *help_text_surface = nullptr;
        VramSurface *item_desc_surface = nullptr;
        VramScreenBlockRegular *keeper_screen_block = nullptr;
        SpriteRegular *cursor;
        SpriteRegular *money_sprite;
        u32 money_display;
        u8 cursor_index = 0;
        bool buy_anything = false;
        bool exiting_shop = false;
};

class ShopGoldEffect : public Object {
    public:
        ShopGoldEffect(Scene &scene, VramSurface &gold_surface, s16 x, s16 y);
        void draw() override;
        void update() override;
    private:
        SpriteRegular sprite;
        s16 x, y;
        s16 vx, vy;
};

#endif