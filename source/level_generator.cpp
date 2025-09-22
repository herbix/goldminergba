#include "game_scene.h"
#include <cstdlib>
#include <vector>
#include <algorithm>

struct generator_item_info {
    CollisionZone zone;
    u8 item_type;
};

typedef void (*LevelGenFunc)(std::vector<generator_item_info> &gen_items);

static void generate_level_1(std::vector<generator_item_info> &gen_items);
static void generate_level_2(std::vector<generator_item_info> &gen_items);
static void generate_level_3(std::vector<generator_item_info> &gen_items);
static void generate_level_4(std::vector<generator_item_info> &gen_items);
static void generate_level_5(std::vector<generator_item_info> &gen_items);
static void generate_level_6(std::vector<generator_item_info> &gen_items);
static void generate_level_7(std::vector<generator_item_info> &gen_items);
static void generate_level_8(std::vector<generator_item_info> &gen_items);
static void generate_level_9(std::vector<generator_item_info> &gen_items);
static void generate_level_10(std::vector<generator_item_info> &gen_items);

static void apply_to_mine_field(MineField &mf, std::vector<generator_item_info> &gen_items);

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

static struct Item::item_info item_infos[] = {
    // weight,        price,  w,  h,   x,  y, palette,       shape,           category,       collect_sound
    { ITEM_WEIGHT(5.00),  11, 13, 10,  0,  0, PALETTE_ITEM1, Item::RECTANGLE, Item::ROCK,    Item::BAD }, // Rock small
    { ITEM_WEIGHT(10.0),  20, 17, 14, -1, -1, PALETTE_ITEM1, Item::RECTANGLE, Item::ROCK,    Item::BAD }, // Rock big
    { ITEM_WEIGHT(10.0), 500, 25, 25, -1,  1, PALETTE_ITEM1, Item::CIRCLE,    Item::OTHER,   Item::GOOD }, // Gold25
    { ITEM_WEIGHT(5.00), 250, 21, 21,  0,  1, PALETTE_ITEM1, Item::CIRCLE,    Item::OTHER,   Item::GOOD }, // Gold20
    { ITEM_WEIGHT(3.30), 100, 14, 14,  0,  1, PALETTE_ITEM1, Item::CIRCLE,    Item::OTHER,   Item::NORMAL }, // Gold14
    { ITEM_WEIGHT(1.43),  50,  8,  7,  0,  0, PALETTE_ITEM1, Item::RECTANGLE, Item::OTHER,   Item::NORMAL }, // Gold8
    { ITEM_WEIGHT(1.00),   1, 13, 13,  0, -2, PALETTE_ITEM2, Item::CIRCLE,    Item::OTHER,   Item::NORMAL }, // Bag
    { ITEM_WEIGHT(1.25),  20, 12, 12,  0,  0, PALETTE_ITEM2, Item::CIRCLE,    Item::BONE,    Item::BAD }, // Skull
    { ITEM_WEIGHT(1.43),   7, 11,  7,  0, -1, PALETTE_ITEM2, Item::RECTANGLE, Item::BONE,    Item::BAD }, // Bone
    { ITEM_WEIGHT(0.90),   1, 15, 16,  0, -1, PALETTE_ITEM2, Item::RECTANGLE, Item::OTHER,   Item::NONE }, // TNT
    { ITEM_WEIGHT(1.25), 600,  7,  6,  0,  0, PALETTE_ITEM3, Item::CIRCLE,    Item::DIAMOND, Item::GOOD }, // Diamond
    { ITEM_WEIGHT(0.90),   2, 12,  9, -1, -1, PALETTE_ITEM3, Item::RECTANGLE, Item::OTHER,   Item::BAD }, // Pig
    { ITEM_WEIGHT(1.25), 602, 12,  9, -1, -1, PALETTE_ITEM3, Item::RECTANGLE, Item::DIAMOND, Item::GOOD }, // Pig with diamond
};

void MineField::generate_level(u16 level) {
    std::vector<generator_item_info> gen_items;
    LevelGenFunc func = level_gen_funcs[level <= 3 ? level : ((level - 4) % 7 + 4)];
    func(gen_items);
    apply_to_mine_field(*this, gen_items);
}

static bool put_item_in_rect(std::vector<generator_item_info> &gen_items, u8 item_type, s16 x1, s16 y1, s16 x2, s16 y2, s16 pig_size = 70) {
    Item::item_info &info = item_infos[item_type];
    CollisionZone zone;
    if (info.shape == Item::RECTANGLE) {
        if (item_type == ITEM_PIG || item_type == ITEM_PIG_DIAMOND) {
            zone.set_size_rectangle(info.width + rand() % 30 + pig_size, 7);
        } else {
            zone.set_size_rectangle(info.width, info.height);
        }
    } else if (info.shape == Item::CIRCLE) {
        zone.set_size_circle(info.width);
    } else {
        return false;
    }

    CollisionZone player_zone;
    player_zone.set_position(75, 0);
    player_zone.set_size_rectangle(90, 70);

    for (u8 i = 0; i < 10; i++) {
        s16 x = x1 + rand() % (x2 - x1);
        s16 y = y1 + rand() % (y2 - y1);
        zone.set_center_position(x, y);

        bool intersects = item_type != ITEM_PIG && item_type != ITEM_PIG_DIAMOND && player_zone.intersects(zone);
        if (!intersects) {       
            for (const generator_item_info &e : gen_items) {
                if (zone.intersects(e.zone)) {
                    intersects = true;
                    break;
                }
            }
        }
        if (!intersects) {
            gen_items.push_back({ .zone = zone, .item_type = item_type });
            return true;
        }
    }
    return false;
}

static void apply_to_mine_field(MineField &mf, std::vector<generator_item_info> &gen_items) {
    std::sort(gen_items.begin(), gen_items.end(),
              [](const generator_item_info &a, const generator_item_info &b) {
                  return a.zone.get_top() < b.zone.get_top();
              });
    for (const generator_item_info &e : gen_items) {
        if (e.item_type == ITEM_PIG || e.item_type == ITEM_PIG_DIAMOND) {
            Pig *pig = mf.create_pig(e.item_type == ITEM_PIG_DIAMOND);
            s32 max_timer = Fixed(e.zone.get_width() - item_infos[e.item_type].width) / Pig::max_move_speed;
            s32 timer = rand() % max_timer;
            bool face_left = (rand() % 2) == 0;
            pig->set_center_position(
                face_left ?
                    e.zone.get_left() + item_infos[e.item_type].width / 2 + s32(Fixed(timer) * Pig::max_move_speed) :
                    e.zone.get_right() - item_infos[e.item_type].width / 2 - s32(Fixed(timer) * Pig::max_move_speed),
                e.zone.get_center_y());
            pig->set_move(face_left, timer + 25, max_timer + 25);
            mf.add(pig);
        } else {
            Item *item = mf.create_item(e.item_type);
            item->set_center_position(e.zone.get_center_x(), e.zone.get_center_y());
            mf.add(item);
        }
    }
}

static void generate_level_1(std::vector<generator_item_info> &gen_items) {
    // 2 gold25, 1~2 bags, 3 gold14, 2 rocks1, 2 rocks2, 4~5 gold8
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 90, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 90, 224, 144);
    
    put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
    if (rand() % 3 == 0) {
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
    }

    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);

    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);

    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 110);
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 110);

    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    if (rand() % 3 == 0) {
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    }
}

static void generate_level_2(std::vector<generator_item_info> &gen_items) {
    // 2 gold25, 1 bag, 2~3 gold14, 4 rocks1, 3 rocks2, 7 gold8, 0~1 diamond
    if (rand() % 3 == 0) {
        // left rocks, right gold
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 100, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 140, 130, 224, 144);

        put_item_in_rect(gen_items, ITEM_BAG, 16, 50, 110, 90);

        put_item_in_rect(gen_items, ITEM_GOLD_14, 130, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 130, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 130, 70, 224, 144);

        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 110, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 110, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 110, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 100, 110, 144);

        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 110, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 110, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 110, 144);
        
        for (u8 i = 0; i < 7; i++) {
            put_item_in_rect(gen_items, ITEM_GOLD_8, 130, 50, 224, 135);
        }
    } else {
        bool has_diamond = (rand() % 2 == 0);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);

        put_item_in_rect(gen_items, ITEM_BAG, 16, 110, 224, 144);

        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
        if (!has_diamond) {
            put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
        } else {
            put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 90, 224, 144);
        }

        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 100, 224, 144);

        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 120);
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 120);
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 120);

        for (u8 i = 0; i < 7; i++) {
            put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 130);
        }
    }
}

static void generate_level_3(std::vector<generator_item_info> &gen_items) {
    // 1 gold25, 1 bag, 3 gold14, 4 rocks1, 3 rocks2, 4 gold8, 1 diamond
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
    put_item_in_rect(gen_items, ITEM_BAG, 16, 90, 224, 110);

    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);

    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);

    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 70, 224, 144);

    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);

    put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 100, 224, 110);
}

static void generate_level_4(std::vector<generator_item_info> &gen_items) {
    // 2 gold20, 1~3 gold14, 4 gold8, 3 rock1, 1 rock2, 2~4 bags, 3 pigs
    if (rand() % 3 == 0) { // items are far
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 100);
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 100);
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 100);

        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);

        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 90, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 90, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 90, 224, 144);
        if (rand() % 2 == 0) {
            put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 90, 224, 144);
            put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 90, 224, 144);
        } else {
            put_item_in_rect(gen_items, ITEM_BAG, 16, 90, 224, 144);
            put_item_in_rect(gen_items, ITEM_BAG, 16, 90, 224, 144);
        }

        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 90, 224, 144);

        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 90, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 90, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 90, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 90, 224, 120);

    } else {
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);
        put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);

        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);

        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        if (rand() % 2 == 0) {
            put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
            put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 144);
        } else {
            put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
            put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        }

        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 50, 224, 144);

        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    }
}

static void generate_level_5(std::vector<generator_item_info> &gen_items) {
    // 2 gold25, 1~2 gold20, 3 gold14, 3 rocks1, 1 rock2, 4 gold8, 1 bags, 3~4 diamonds, 3 pigs
    put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);
    put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);
    put_item_in_rect(gen_items, ITEM_PIG, 94, 60, 146, 120);

    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);

    bool additional_diamond = rand() % 2 == 0;
    put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);
    if (!additional_diamond) {
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 110, 224, 144);
    }

    put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);

    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);

    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);

    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 50, 224, 144);

    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);

    put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 100, 80, 130);
    put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 100, 224, 130);
    put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 100, 224, 130);
    if (additional_diamond) {
        put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 100, 224, 130);
    }
}

static void generate_level_6(std::vector<generator_item_info> &gen_items) {
    // 1 gold25, 3 gold14, 3 rocks1, 3 rocks2, 7 gold8, 1 bag, 4 pig with diamond
    put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 60, 146, 144);
    put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 60, 146, 144);
    put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 100, 146, 144);
    put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 100, 146, 144);
    
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
    
    put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
    
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);
    put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 80, 224, 130);
    
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 90, 224, 144);
    
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 50, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 70, 224, 144);
    put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 70, 224, 144);

    for (u8 i = 0; i < 7; i++) {
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 110);
    }
}

static void generate_level_7(std::vector<generator_item_info> &gen_items) {
    // 3 gold25, 2 gold20, 2 gold8, 1 bag, 2 skull, 2 bone, 6 pigs, 2 tnt
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);
    put_item_in_rect(gen_items, ITEM_PIG, 40, 60, 200, 144, 40);

    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 110, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 110, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 110, 224, 144);

    put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 90, 224, 144);
    put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 90, 224, 144);

    put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);

    put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 120);
    put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 120);

    put_item_in_rect(gen_items, ITEM_SKULL, 16, 60, 224, 120);
    put_item_in_rect(gen_items, ITEM_SKULL, 16, 60, 224, 120);

    put_item_in_rect(gen_items, ITEM_BONE, 16, 60, 224, 120);
    put_item_in_rect(gen_items, ITEM_BONE, 16, 60, 224, 120);

    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
    put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
}

static void generate_level_8(std::vector<generator_item_info> &gen_items) {
    // 2/3 8 diamonds, 2 bags, 3 pigs with diamond, 5 tnt
    // 1/3 5 gold25, 4 diamonds, 9 rock1, 7 rock2, 2 tnt
    if (rand() % 3 == 0) {
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);

        put_item_in_rect(gen_items, ITEM_TNT, 16, 80, 120, 110);
        put_item_in_rect(gen_items, ITEM_TNT, 120, 80, 224, 110);

        for (u8 i = 0; i < 9; i++) {
            put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 60, 224, 120);
        }
        for (u8 i = 0; i < 7; i++) {
            put_item_in_rect(gen_items, ITEM_ROCK_2, 16, 60, 224, 120);
        }

        put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 100, 80, 144);
        put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 100, 224, 144);
        put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 120, 224, 144);
        put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 120, 80, 144);
        
    } else {
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 80, 146, 144);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 80, 146, 144);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 94, 60, 146, 144);

        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);

        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 140);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 140);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 140);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 140);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 140);

        for (u8 i = 0; i < 8; i++) {
            if (i % 2 == 0) {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 50 + i * 8, 80, 140);
            } else {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 50 + i * 8, 224, 140);
            }
        }
    }
}

static void generate_level_9(std::vector<generator_item_info> &gen_items) {
    // 2/3 2 gold25, 1 gold8, 7 diamonds, 4 pig with diamonds, 3 bags, 1 skull, 1 bone, 7 tnt
    // 1/3 6 pigs, 7 pigs with diamonds, 1 bag, 1 tnt
    if (rand() % 3 == 0) {
        put_item_in_rect(gen_items, ITEM_TNT, 100, 80, 140, 100);
        
        put_item_in_rect(gen_items, ITEM_BAG, 100, 120, 144, 144);

        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 70, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 50, 50, 200, 144, 40);

        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);
        put_item_in_rect(gen_items, ITEM_PIG, 40, 50, 200, 144, 40);

    } else {
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 60, 60, 200, 90, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 60, 60, 200, 90, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 80, 60, 200, 120, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 80, 60, 200, 120, 40);

        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 80);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 80);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 90, 224, 110);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 90, 224, 110);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 120, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 120, 224, 144);
        if (rand() % 2 == 0) {
            put_item_in_rect(gen_items, ITEM_TNT, 16, 120, 224, 144);
        } else {
            put_item_in_rect(gen_items, ITEM_TNT, 16, 90, 224, 110);
        }
        
        put_item_in_rect(gen_items, ITEM_SKULL, 16, 60, 224, 130);
        put_item_in_rect(gen_items, ITEM_BONE, 16, 60, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);

        for (u8 i = 0; i < 7; i++) {
            if (i % 2 == 0) {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 70 + i * 8, 80, 140);
            } else {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 70 + i * 8, 224, 140);
            }
        }
    }
}

static void generate_level_10(std::vector<generator_item_info> &gen_items) {
    // 2/3 2 gold25, 1 gold8, 7 diamonds, 4 pig with diamonds, 1 bags, 1 skull, 1 bone, 6 tnt
    // 1/3 5 gold25, 5 gold20, 5 gold14, 6 gold8, 5 rock1
    if (rand() % 3 == 0) {
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 115, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 115, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 115, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 115, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 115, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 100, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 100, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 100, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 100, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_20, 16, 100, 224, 130);
        
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 224, 144);
        put_item_in_rect(gen_items, ITEM_ROCK_1, 16, 50, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 120);
        put_item_in_rect(gen_items, ITEM_GOLD_14, 16, 70, 224, 120);
        
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);

    } else {
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 60, 60, 200, 90, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 60, 60, 200, 90, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 80, 90, 200, 120, 40);
        put_item_in_rect(gen_items, ITEM_PIG_DIAMOND, 80, 90, 200, 120, 40);

        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        put_item_in_rect(gen_items, ITEM_GOLD_25, 16, 130, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_BAG, 16, 60, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        put_item_in_rect(gen_items, ITEM_TNT, 16, 60, 224, 144);
        
        put_item_in_rect(gen_items, ITEM_SKULL, 16, 60, 224, 130);
        put_item_in_rect(gen_items, ITEM_BONE, 16, 60, 224, 130);
        put_item_in_rect(gen_items, ITEM_GOLD_8, 16, 50, 224, 100);

        for (u8 i = 0; i < 7; i++) {
            if (i % 2 == 0) {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 16, 70 + i * 8, 80, 140);
            } else {
                put_item_in_rect(gen_items, ITEM_DIAMOND, 160, 70 + i * 8, 224, 140);
            }
        }
    }
}

Item* MineField::create_item(u8 item_type) {
    if (item_type == ITEM_TNT) {
        return new TNT(*this, item_infos[item_type], *item_surfaces[item_type], *item_surfaces[ITEM_IMG_TNT_REMAINING]);
    }

    if (item_type == ITEM_BAG) {
        return new Bag(*this, item_infos[item_type], *item_surfaces[item_type]);
    }

    if (item_type >= item_surfaces.size()) {
        return nullptr;
    }

    Item::item_info &info = item_infos[item_type];
    return new Item(*this, info, *item_surfaces[item_type]);
}

Pig* MineField::create_pig(bool has_diamond) {
    Item::item_info &info = item_infos[has_diamond ? ITEM_PIG_DIAMOND : ITEM_PIG];
    return new Pig(*this, info, has_diamond, pig_anim_surfaces);
}
