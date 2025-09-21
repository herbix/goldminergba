#ifndef _GAME_STATE_H_
#define _GAME_STATE_H_

#include <tonc_types.h>

class GameState {
    public:
        u32 money;
        u32 money_target;
        u16 level;
        u16 time; // in frames, 60 frames = 1 second
        u16 num_dynamite;
        bool strength;
        bool strength_tonic;
        bool lucky_clover;
        bool rock_collector_book;
        bool bone_collector_book;
        bool diamond_polish;

        void reset();
        void next_level();
        void enter_shop();
};

class SaveState {
    public:
        u32 magic; // MINE
        u32 max_money;
        u16 max_level;
        void load();
        void save() const;
};

extern GameState game_state;
extern SaveState save_state;

#endif