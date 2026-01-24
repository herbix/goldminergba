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

class DmgSoundPlayer {
    public:
        // duty: 0-3, 0: 1/8, 1-3: n/4
        // length: 0-64 (0: infinite), n/256 seconds
        // rate: use SND_RATE
        // volume: 0-15
        // step_time: 0-7, time between volume changes: n/64 seconds
        // sweep_number: 0-7, number of sweep shifts (T = T +- (T / 2^n))
        // sweep_step_time: 0-7, time between sweep changes: n/128 seconds
        void play_square1(u8 duty, u8 length, u16 rate,
            u8 initial_volume = 15, bool increase = false, u8 step_time = 0,
            u8 sweep_number = 0, u8 sweep_step_time = 0, bool sweep_down = false);
        void play_square1_raw(u16 control, u16 freq, u16 sweep);

        // duty: 0-3, 0: 1/8, 1-3: n/4
        // length: 0-64 (0: infinite), n/256 seconds
        // rate: use SND_RATE
        // volume: 0-15
        // step_time: 0-7, time between volume changes: n/64 seconds
        void play_square2(u8 duty, u8 length, u16 rate,
            u8 initial_volume = 15, bool increase = false, u8 step_time = 0);
        void play_square2_raw(u16 control, u16 freq);

        // length: 0-64 (0: infinite), n/256 seconds
        // Clock divider frequency (with f=4.194304 Mhz/8):
        // 0: f*2
        // other: f/n
        // Counter Pre-Stepper frequency (with Q=clock divider's output frequency):
        // 0-13: Q/(2^(n+1))
        // 14-15: not used
        // volume: 0-15
        // step_time: 0-7, time between volume changes: n/64 seconds
        void play_noise(u8 length, u8 clock_divider, u8 pre_stepper, bool seven_stages,
            u8 initial_volume = 15, bool increase = false, u8 step_time = 0);
        void play_noise_raw(u16 control, u16 freq);

        void swap_wave_bank();
        void fill_wave_bank(u32 v0, u32 v1, u32 v2, u32 v3);

        // length: 0-255 (0: infinite), n/256 seconds
        // rate: use SND_RATE
        // volume: 0 (mute), 1 (100%), 4 (75%), 2 (50%), 3 (25%)
        void play_wave(u8 length, u16 rate, u8 volume = 1, bool bank64 = false);
        void play_wave_raw(u16 control, u16 freq, bool bank64 = false);

        void stop_square1();
        void stop_square2();
        void stop_noise();
        void stop_wave();

        // volume: 0-7
        void set_volume(u8 volume);
};

class MusicPlayer {
    public:
        void play(MusicData music);
        void stop();
};

extern DirectSoundPlayer direct_sound_player;
extern DmgSoundPlayer dmg_sound_player;
extern MusicPlayer music_player;

#endif