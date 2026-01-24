#include "audio.h"

//============================= DirectSoundPlayer ============================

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

// ============================= DmgSoundPlayer ============================

DmgSoundPlayer dmg_sound_player;
static u8 dmg_volume = 7;

#define WAVE_VOLUME(v) (((v) & 0x7) << 0xD)
#define WAVE_ENABLE (1 << 7)
#define WAVE_BANK64 (1 << 5)
#define WAVE_BANK32 0
#define WAVE_BANK_SELECT_MASK (1 << 6)

static u16 snddmgcnt_cache = 0;
static u16 snd3sel_cache = 0;

void DmgSoundPlayer::play_square1(u8 duty, u8 length, u16 rate, u8 initial_volume, bool increase, u8 step_time, u8 sweep_number, u8 sweep_step_time, bool sweep_down) {
    bool timed = (length != 0);
    length = 64 - (length > 64 ? 64 : length);

    u16 freq = SFREQ_BUILD(rate, timed, true);
    u16 sweep = SSW_BUILD(sweep_number, sweep_down, sweep_step_time);
    u16 control = SSQR_ENV_BUILD(initial_volume, increase, step_time) | SSQR_DUTY(duty) | SSQR_LEN(length);
    this->play_square1_raw(control, freq, sweep);
}

void DmgSoundPlayer::play_square1_raw(u16 control, u16 freq, u16 sweep) {
    snddscnt_cache |= SDS_DMG100;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    snddmgcnt_cache |= SDMG_LVOL(dmg_volume) | SDMG_RVOL(dmg_volume) | SDMG_LSQR1 | SDMG_RSQR1;
    REG_SNDDMGCNT = snddmgcnt_cache;

    REG_SND1FREQ = freq;
    REG_SND1SWEEP = sweep;
    REG_SND1CNT = control;
}

void DmgSoundPlayer::play_square2(u8 duty, u8 length, u16 rate, u8 initial_volume, bool increase, u8 step_time) {
    bool timed = (length != 0);
    length = 64 - (length > 64 ? 64 : length);

    u16 freq = SFREQ_BUILD(rate, timed, true);
    u16 control = SSQR_ENV_BUILD(initial_volume, increase, step_time) | SSQR_DUTY(duty) | SSQR_LEN(length);
    this->play_square2_raw(control, freq);
}

void DmgSoundPlayer::play_square2_raw(u16 control, u16 freq) {
    snddscnt_cache |= SDS_DMG100;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    snddmgcnt_cache |= SDMG_LVOL(dmg_volume) | SDMG_RVOL(dmg_volume) | SDMG_LSQR2 | SDMG_RSQR2;
    REG_SNDDMGCNT = snddmgcnt_cache;

    REG_SND2FREQ = freq;
    REG_SND2CNT = control;
}

void DmgSoundPlayer::play_noise(u8 length, u8 clock_divider, u8 pre_stepper, bool seven_stages, u8 initial_volume, bool increase, u8 step_time) {
    bool timed = (length != 0);
    length = 64 - (length > 64 ? 64 : length);

    // Clock divider frequency (with f=4.194304 Mhz/8)
    // 0: f*2
    // other: f/n

    // Counter Pre-Stepper frequency (with Q=clock divider's output frequency):
    // 0-13: Q/(2^(n+1))
    // 14-15: not used

    u8 rate = (clock_divider & 0x7) | (seven_stages ? 0x8 : 0) | ((pre_stepper & 0xF) << 4);
    u16 freq = SFREQ_BUILD(rate, timed, true);
    u16 control = SSQR_ENV_BUILD(initial_volume, increase, step_time) | SSQR_LEN(length);
    this->play_noise_raw(control, freq);
}

void DmgSoundPlayer::play_noise_raw(u16 control, u16 freq) {
    snddscnt_cache |= SDS_DMG100;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    snddmgcnt_cache |= SDMG_LVOL(dmg_volume) | SDMG_RVOL(dmg_volume) | SDMG_LNOISE | SDMG_RNOISE;
    REG_SNDDMGCNT = snddmgcnt_cache;

    REG_SND4FREQ = freq;
    REG_SND4CNT = control;
}

void DmgSoundPlayer::swap_wave_bank() {
    REG_SNDSTAT = SSTAT_ENABLE;
    snd3sel_cache ^= WAVE_BANK_SELECT_MASK;
    REG_SND3SEL = snd3sel_cache;
}

void DmgSoundPlayer::fill_wave_bank(u32 v0, u32 v1, u32 v2, u32 v3) {
    REG_SNDSTAT = SSTAT_ENABLE;
    REG_WAVE_RAM0 = v0;
    REG_WAVE_RAM1 = v1;
    REG_WAVE_RAM2 = v2;
    REG_WAVE_RAM3 = v3;
}

void DmgSoundPlayer::play_wave(u8 length, u16 rate, u8 volume, bool bank64) {
    bool timed = length != 0;
    length = 256 - length;

    u16 freq = SFREQ_BUILD(rate, timed, true);
    u16 control = WAVE_VOLUME(volume) | SSQR_LEN(length);
    this->play_wave_raw(control, freq, bank64);
}

void DmgSoundPlayer::play_wave_raw(u16 control, u16 freq, bool bank64) {
    snddscnt_cache |= SDS_DMG100;
    REG_SNDDSCNT = snddscnt_cache;
    REG_SNDSTAT = SSTAT_ENABLE;

    snddmgcnt_cache |= SDMG_LVOL(dmg_volume) | SDMG_RVOL(dmg_volume) | SDMG_LWAVE | SDMG_RWAVE;
    REG_SNDDMGCNT = snddmgcnt_cache;

    REG_SND3FREQ = freq;
    REG_SND3CNT = control;
    snd3sel_cache = (bank64 ? WAVE_BANK64 : WAVE_BANK32) | (snd3sel_cache & WAVE_BANK_SELECT_MASK) | WAVE_ENABLE;
    REG_SND3SEL = snd3sel_cache;
}

void DmgSoundPlayer::stop_square1() {
    REG_SNDDMGCNT &= ~(SDMG_LSQR1 | SDMG_RSQR1);
}

void DmgSoundPlayer::stop_square2() {
    REG_SNDDMGCNT &= ~(SDMG_LSQR2 | SDMG_RSQR2);
}

void DmgSoundPlayer::stop_noise() {
    REG_SNDDMGCNT &= ~(SDMG_LNOISE | SDMG_RNOISE);
}

void DmgSoundPlayer::stop_wave() {
    REG_SNDDMGCNT &= ~(SDMG_LWAVE | SDMG_RWAVE);
    //snd3sel_cache &= ~WAVE_ENABLE;
    //REG_SND3SEL = snd3sel_cache;
}

void DmgSoundPlayer::set_volume(u8 volume) {
    dmg_volume = volume > 7 ? 7 : volume;
    snddmgcnt_cache &= ~(SDMG_LVOL(7) | SDMG_RVOL(7));
    snddmgcnt_cache |= SDMG_LVOL(dmg_volume) | SDMG_RVOL(dmg_volume);
    REG_SNDDMGCNT = snddmgcnt_cache;
}

// ============================ MusicPlayer ============================

MusicPlayer music_player;

void *music_cmd_ptr = nullptr;
void *music_end_ptr = nullptr;

static void loop_music_player_data() {
    if (music_cmd_ptr == nullptr) {
        return;
    }

    MusicData::music_command_data *cmd = (MusicData::music_command_data*)music_cmd_ptr;
    while ((u32)music_cmd_ptr < (u32)music_end_ptr && cmd->type != MusicData::WAIT) {
        switch (cmd->type)
        {
            case MusicData::SQR1:
                dmg_sound_player.play_square1_raw(
                    cmd->param.note.control,
                    cmd->param.note.freq,
                    cmd->param.note.sweep);
                break;
            case MusicData::SQR2:
                dmg_sound_player.play_square2_raw(
                    cmd->param.note.control,
                    cmd->param.note.freq);
                break;
            case MusicData::WAVE:
                dmg_sound_player.play_wave_raw(
                    cmd->param.note.control,
                    cmd->param.note.freq,
                    false);
                break;
            case MusicData::NOISE:
                dmg_sound_player.play_noise_raw(
                    cmd->param.note.control,
                    cmd->param.note.freq);
                break;
            case MusicData::STOP_SQR1:
                dmg_sound_player.stop_square1();
                break;
            case MusicData::STOP_SQR2:
                dmg_sound_player.stop_square2();
                break;
            case MusicData::STOP_WAVE:
                dmg_sound_player.stop_wave();
                break;
            case MusicData::STOP_NOISE:
                dmg_sound_player.stop_noise();
                break;
            case MusicData::SET_WAVE:
                dmg_sound_player.fill_wave_bank(
                    cmd->param.wave_data[0] | ((u32)cmd->param.wave_data[1] << 16),
                    cmd->param.wave_data[2] | ((u32)cmd->param.wave_data[3] << 16),
                    cmd->param.wave_data[4] | ((u32)cmd->param.wave_data[5] << 16),
                    cmd->param.wave_data[6] | ((u32)cmd->param.wave_data[7] << 16));
                dmg_sound_player.swap_wave_bank();
                break;
            case MusicData::GOTO:
                music_cmd_ptr = (void*)((u8*)music_cmd_ptr + cmd->param.word_offset * 2);
                break;
        }

        music_cmd_ptr = (void*)((u8*)music_cmd_ptr + cmd->length);
        cmd = (MusicData::music_command_data*)music_cmd_ptr;
    }

    if ((u32)music_cmd_ptr >= (u32)music_end_ptr) {
        return;
    }

    if (cmd->type == MusicData::WAIT) {
        music_cmd_ptr = (void*)((u8*)music_cmd_ptr + cmd->length);
        
        REG_TM3D = 0xFFFF - cmd->param.time;
        REG_TM3CNT = 0;
        REG_TM3CNT = TM_ENABLE | TM_FREQ_256 | TM_IRQ;
        return;
    }

    REG_TM3CNT = 0;
    irq_delete(II_TIMER3);
}

static void music_player_timer3_isr() {
    loop_music_player_data();
}

void MusicPlayer::play(MusicData music) {
    music_cmd_ptr = (void*)music.data;
    music_end_ptr = (void*)((u8*)music.data + music.size);
    irq_add(II_TIMER3, music_player_timer3_isr);

    loop_music_player_data();
}

void MusicPlayer::stop() {
    music_cmd_ptr = nullptr;
    music_end_ptr = nullptr;
    REG_TM3CNT = 0;
    irq_delete(II_TIMER3);
}