#ifndef _AUDIO_H_
#define _AUDIO_H_

#include <tonc_types.h>
#include "bin_data.h"

class DirectSoundPlayer {
    public:
        // use DMA1 and timer0
        void play_a(SoundData sound);
        // use DMA2, timer1 and timer2, more efficient
        void play_b(SoundData sound, bool loop = false);
        void play(SoundData sound) {
            if (!is_playing_b()) {
                play_b(sound);
            } else {
                if (is_playing_a()) {
                    stop_a();
                }
                play_a(sound);
            }
        }

        void stop_a();
        void stop_b();

        bool is_playing_a() const;
        bool is_playing_b() const;
};

extern DirectSoundPlayer direct_sound_player;

#endif