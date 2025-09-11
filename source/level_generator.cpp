#include "game.h"
#include <cstdlib>

typedef void (*LevelGenFunc)(MineField &mf);

static void generate_level_1(MineField &mf);
static void generate_level_2(MineField &mf);
static void generate_level_3(MineField &mf);
static void generate_level_4(MineField &mf);
static void generate_level_5(MineField &mf);
static void generate_level_6(MineField &mf);
static void generate_level_7(MineField &mf);
static void generate_level_8(MineField &mf);
static void generate_level_9(MineField &mf);
static void generate_level_10(MineField &mf);

static LevelGenFunc level_gen_funcs[] = {
    nullptr, // level 0
    generate_level_1, // level 1
    generate_level_2, // level 2
    generate_level_3, // level 3
    generate_level_4, // level 4
    generate_level_5, // level 5
    generate_level_6, // level 6
    generate_level_7, // level 7
    generate_level_8, // level 8
    generate_level_9, // level 9
    generate_level_10, // level 10
};

void MineField::generate_level(u16 level) {
    generate_level_3(*this);
    /*
    LevelGenFunc func = level_gen_funcs[level <= 3 ? level : ((level - 4) % 7 + 4)];
    func(*this);*/
}

static bool put_item_in_rect(MineField &mf, u8 item_type, s16 x1, s16 y1, s16 x2, s16 y2) {
    Item *item = mf.create_item(item_type);
    for (u8 i = 0; i < 10; i++) {
        s16 x = x1 + rand() % (x2 - x1);
        s16 y = y1 + rand() % (y2 - y1);
        item->set_center_position(x, y);
        if (!mf.intersects_any_item(item->get_collision_zone())) {
            mf.add(item);
            return true;
        }
    }
    delete item;
    return false;
}

/*
Pig *pig;
mf.add(pig = mf.create_pig(false));
pig->set_center_position(200, 120);
pig->set_move(true, 80);
mf.add(pig = mf.create_pig(true));
pig->set_center_position(60, 80);
pig->set_move(false, 120);*/

static void generate_level_1(MineField &mf) {
    // 2 gold25, 1~2 bags, 3 gold14, 2 rocks1, 2 rocks2, 4~5 gold8
    put_item_in_rect(mf, ITEM_GOLD_25, 16, 90, 224, 144);
    put_item_in_rect(mf, ITEM_GOLD_25, 16, 90, 224, 144);
    
    put_item_in_rect(mf, ITEM_BAG, 16, 60, 224, 144);
    if (rand() % 3 == 0) {
        put_item_in_rect(mf, ITEM_BAG, 16, 60, 224, 144);
    }

    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);

    put_item_in_rect(mf, ITEM_ROCK_1, 16, 90, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_1, 16, 90, 224, 144);

    put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 224, 110);
    put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 224, 110);

    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    if (rand() % 3 == 0) {
        put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    }
}

static void generate_level_2(MineField &mf) {
    // 2 gold25, 1 bag, 2~3 gold14, 4 rocks1, 3 rocks2, 7 gold8, 0~1 diamond
    if (rand() % 3 == 0) {
        // left rocks, right gold
        put_item_in_rect(mf, ITEM_GOLD_25, 16, 130, 100, 144);
        put_item_in_rect(mf, ITEM_GOLD_25, 140, 130, 224, 144);

        put_item_in_rect(mf, ITEM_BAG, 16, 50, 110, 90);

        put_item_in_rect(mf, ITEM_GOLD_14, 130, 70, 224, 144);
        put_item_in_rect(mf, ITEM_GOLD_14, 130, 70, 224, 144);
        put_item_in_rect(mf, ITEM_GOLD_14, 130, 70, 224, 144);

        put_item_in_rect(mf, ITEM_ROCK_1, 16, 50, 110, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 60, 110, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 110, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 100, 110, 144);

        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 110, 144);
        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 110, 144);
        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 110, 144);
        
        for (u8 i = 0; i < 7; i++) {
            put_item_in_rect(mf, ITEM_GOLD_8, 130, 50, 224, 135);
        }
    } else {
        bool has_diamond = (rand() % 2 == 0);
        put_item_in_rect(mf, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(mf, ITEM_GOLD_25, 16, 130, 224, 144);

        put_item_in_rect(mf, ITEM_BAG, 16, 110, 224, 144);

        put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
        put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
        if (!has_diamond) {
            put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
        } else {
            put_item_in_rect(mf, ITEM_DIAMOND, 16, 90, 224, 144);
        }

        put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(mf, ITEM_ROCK_1, 16, 100, 224, 144);

        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 224, 120);
        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 224, 120);
        put_item_in_rect(mf, ITEM_ROCK_2, 16, 60, 224, 120);

        for (u8 i = 0; i < 7; i++) {
            put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 130);
        }
    }
}

static void generate_level_3(MineField &mf) {
    // 1 gold25, 1 bag, 3 gold14, 4 rocks1, 3 rocks2, 4 gold8, 1 diamond
    put_item_in_rect(mf, ITEM_GOLD_25, 16, 130, 224, 144);
    put_item_in_rect(mf, ITEM_BAG, 16, 90, 224, 110);

    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_GOLD_14, 16, 70, 224, 144);

    put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_1, 16, 70, 224, 144);

    put_item_in_rect(mf, ITEM_ROCK_2, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_2, 16, 70, 224, 144);
    put_item_in_rect(mf, ITEM_ROCK_2, 16, 70, 224, 144);

    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(mf, ITEM_GOLD_8, 16, 50, 224, 100);

    put_item_in_rect(mf, ITEM_DIAMOND, 16, 100, 224, 110);
}

static void generate_level_4(MineField &mf) {
}

static void generate_level_5(MineField &mf) {
}

static void generate_level_6(MineField &mf) {
}

static void generate_level_7(MineField &mf) {
}

static void generate_level_8(MineField &mf) {
}

static void generate_level_9(MineField &mf) {
}

static void generate_level_10(MineField &mf) {
}