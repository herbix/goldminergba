#include "audio.h"

DirectSoundPlayer direct_sound_player;

static u16 snddscnt_cache = 0;
static u32 play_sound_ds_a_size = 0;
static const void *play_sound_ds_b_data;
static u32 play_sound_ds_b_size_original;
static u32 play_sound_ds_b_size = 0;
static bool play_sound_ds_b_loop;
static bool playing_sound_ds_a = false;
static bool playing_sound_ds_b = false;

static void play_sound_ds_a(const void *sound_data, u32 sound_size_in_bytes);
static void play_sound_ds_b(const void *sound_data, u32 sound_size_in_bytes, bool loop);
static void stop_sound_ds_a();
static void stop_sound_ds_b();

void DirectSoundPlayer::play_a(SoundData sound) {
    play_sound_ds_a(sound.data, sound.size);
}

void DirectSoundPlayer::play_b(SoundData sound, bool loop) {
    play_sound_ds_b(sound.data, sound.size, loop);
}

void DirectSoundPlayer::stop_a() {
    stop_sound_ds_a();
}

void DirectSoundPlayer::stop_b() {
    stop_sound_ds_b();
}

bool DirectSoundPlayer::is_playing_a() const {
    return playing_sound_ds_a;
}

bool DirectSoundPlayer::is_playing_b() const {
    return playing_sound_ds_b;
}

static void play_sound_ds_a_timer0_isr() {
    play_sound_ds_a_size--;
    if (play_sound_ds_a_size == 0) {
        stop_sound_ds_a();
    }
}

static void play_sound_ds_a(const void *sound_data, u32 sound_size_in_bytes) {
    snddscnt_cache |= SDS_A100 | SDS_AL | SDS_AR | SDS_ATMR0 | SDS_ARESET;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    REG_DMA1CNT = 0;
    REG_DMA1SAD = (u32)sound_data;
    REG_DMA1DAD = (u32)&REG_FIFO_A;
    REG_DMA1CNT = DMA_ENABLE | DMA_AT_REFRESH | DMA_32 | DMA_REPEAT | DMA_DST_FIXED | DMA_SRC_INC | DMA_COUNT(0);

    play_sound_ds_a_size = sound_size_in_bytes;

    REG_TM0CNT = 0;
    irq_add(II_TIMER0, play_sound_ds_a_timer0_isr);
    REG_TM0D = 0xFFFF;
    REG_TM0CNT = TM_ENABLE | TM_FREQ_1024 | TM_IRQ;
    playing_sound_ds_a = true;
}

static void play_sound_ds_b_timer2_isr() {
    if (play_sound_ds_b_size > 0x10000) {
        play_sound_ds_b_size -= 0x10000;
        if (play_sound_ds_b_size < 0x10000) {
            REG_TM2D = 0x10000 - play_sound_ds_b_size;
            REG_TM2CNT = 0;
            REG_TM2CNT = TM_ENABLE | TM_IRQ | TM_CASCADE;
        }

        return;
    }

    if (play_sound_ds_b_loop) {
        play_sound_ds_b(play_sound_ds_b_data, play_sound_ds_b_size_original, true);
    } else {
        stop_sound_ds_b();
    }
}

static void play_sound_ds_b(const void *sound_data, u32 sound_size_in_bytes, bool loop) {
    snddscnt_cache |= SDS_B100 | SDS_BL | SDS_BR | SDS_BTMR1 | SDS_BRESET;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    REG_DMA2CNT = 0;
    REG_DMA2SAD = (u32)sound_data;
    REG_DMA2DAD = (u32)&REG_FIFO_B;
    REG_DMA2CNT = DMA_ENABLE | DMA_AT_REFRESH | DMA_32 | DMA_REPEAT | DMA_DST_FIXED | DMA_SRC_INC | DMA_COUNT(0);
    
    play_sound_ds_b_data = sound_data;
    play_sound_ds_b_size_original = play_sound_ds_b_size = sound_size_in_bytes;
    play_sound_ds_b_loop = loop;

    REG_TM1CNT = 0;
    REG_TM1D = 0xFFFF;
    REG_TM1CNT = TM_ENABLE | TM_FREQ_1024;

    REG_TM2CNT = 0;
    irq_add(II_TIMER2, play_sound_ds_b_timer2_isr);
    REG_TM2D = play_sound_ds_b_size > 0x10000 ? 0 : 0x10000 - play_sound_ds_b_size;
    REG_TM2CNT = TM_ENABLE | TM_IRQ | TM_CASCADE;
    playing_sound_ds_b = true;
}

void stop_sound_ds_a() {
    REG_TM0CNT = 0;
    REG_DMA1CNT = 0;
    snddscnt_cache &= ~(SDS_A100 | SDS_AL | SDS_AR | SDS_ATMR0 | SDS_ARESET);
    REG_SNDDSCNT = snddscnt_cache;
    irq_delete(II_TIMER0);
    playing_sound_ds_a = false;
}

void stop_sound_ds_b() {
    REG_TM1CNT = 0;
    REG_TM2CNT = 0;
    REG_DMA2CNT = 0;
    snddscnt_cache &= ~(SDS_B100 | SDS_BL | SDS_BR | SDS_BTMR1 | SDS_BRESET);
    REG_SNDDSCNT = snddscnt_cache;
    irq_delete(II_TIMER2);
    playing_sound_ds_b = false;
}


