#include <nds.h>
#include <fat.h>
#include <maxmod9.h>
#include <string.h>

#include "synth/wavetables.h"
#include "synth/dsp.h"
#include "ui/controls.h"
#include "ui/render.h"

static SynthEngine g_synth;
static UiState     g_ui;

static volatile bool g_shutting_down = false;

/* Cached RAM framebuffers (Main RAM, 32-byte aligned for DMA; NEVER in DTCM) */
static uint16_t ALIGN(32) g_fb_top[SCREEN_W * SCREEN_H];
static uint16_t ALIGN(32) g_fb_bot[SCREEN_W * SCREEN_H];

static mm_word audio_stream_callback(mm_word length, mm_addr dest, mm_stream_formats format) {
    (void)format;
    if (g_shutting_down) {
        memset(dest, 0, (size_t)length * 4u);
        return length;
    }
    synth_render_block(&g_synth, (int16_t *)dest, (int)length);
    return length;
}

static uint32_t fnv1a_hash(const void *data, size_t len, uint32_t seed) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t h = seed;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

static uint32_t compute_top_chrome_hash(const UiState *ui, const SynthEngine *s) {
    uint32_t h = 2166136261u;
    h = fnv1a_hash(&ui->mode, sizeof(ui->mode), h);
    h = fnv1a_hash(&ui->active_knob, sizeof(ui->active_knob), h);
    h = fnv1a_hash(&ui->subpage[ui->mode], 1, h);
    h = fnv1a_hash(&s->bank.active_category, 1, h);
    h = fnv1a_hash(&s->bank.master_vol, 1, h);
    h = fnv1a_hash(&s->bank.current_preset, 2, h);
    h = fnv1a_hash(&s->bank.bpm, 1, h);
    h = fnv1a_hash(&s->bank.seq_len, 1, h);
    h = fnv1a_hash(&s->seq_edit_step, 1, h);
    h = fnv1a_hash(&ui->seq_deck_mode, sizeof(ui->seq_deck_mode), h);
    h = fnv1a_hash(&ui->seq_page, 1, h);
    h = fnv1a_hash(&s->bank.live_patch, sizeof(s->bank.live_patch), h);
    if (ui->mode == MODE_SEQ) {
        h = fnv1a_hash(&s->bank.seq[s->seq_edit_step & 63u], sizeof(SeqStep), h);
    }
    return h;
}

static uint32_t compute_bottom_hash(const UiState *ui, const SynthEngine *s) {
    uint32_t h = (uint32_t)ui->mode;
    h |= ((uint32_t)(ui->active_btn & 0xFF) << 4);
    h |= ((uint32_t)(ui->active_key & 0xFF) << 12);
    h |= ((uint32_t)(ui->octave + 4) << 20);
    h |= ((uint32_t)(s->hold_active ? 1u : 0u) << 24);
    h |= ((uint32_t)(s->seq_playing ? 1u : 0u) << 25);
    h |= ((uint32_t)(s->seq_rec_arm ? 1u : 0u) << 26);
    h |= ((uint32_t)(s->seq_gate_open ? 1u : 0u) << 27);
    h |= ((uint32_t)(s->bank.live_patch.arp_on ? 1u : 0u) << 28);
    h |= ((uint32_t)(ui->turchese_grid_mode ? 1u : 0u) << 29);
    h |= ((uint32_t)(ui->seq_deck_mode ? 1u : 0u) << 30);
    h ^= ((uint32_t)s->arp_latch_count << 2);
    h ^= ((uint32_t)(ui->seq_page & 3u) << 6);
    h ^= ((uint32_t)(s->bank.live_patch.scale_type & 15u) << 8);
    h ^= ((uint32_t)(s->bank.live_patch.scale_root & 15u) << 12);
    h ^= ((uint32_t)s->last_seq_note << 16);
    if (ui->seq_deck_mode) {
        h = fnv1a_hash(&s->seq_edit_step, 1, h);
        h = fnv1a_hash(&s->seq_cur_step, 1, h);
        h = fnv1a_hash(&s->bank.seq_len, 1, h);
        h = fnv1a_hash(&s->bank.bpm, 1, h);
        h = fnv1a_hash(s->bank.seq, sizeof(s->bank.seq), h);
    }
    return h;
}

static void present_both_screens(int bg_main, int bg_sub) {
    DC_FlushRange(g_fb_top, sizeof(g_fb_top));
    DC_FlushRange(g_fb_bot, sizeof(g_fb_bot));
    swiWaitForVBlank();
    while (dmaBusy(3)) {}
    dmaCopyWords(3, g_fb_top, bgGetGfxPtr(bg_main), sizeof(g_fb_top));
    dmaCopyWords(3, g_fb_bot, bgGetGfxPtr(bg_sub),  sizeof(g_fb_bot));
}

static void run_levelbeat_intro(int bg_main, int bg_sub) {
    bool skip = false;

    /* Fade-in Level Beat Studio Emblem (18 frames) */
    for (int f = 0; f < 18 && !skip; f++) {
        uint8_t br = (uint8_t)((f * 31) / 17);
        uint8_t pr = (uint8_t)((f * 20) / 17);
        render_studio_splash(g_fb_top, g_fb_bot, br, pr);
        present_both_screens(bg_main, bg_sub);
        scanKeys();
        if (keysDown() & (KEY_A | KEY_B | KEY_START | KEY_TOUCH)) skip = true;
    }

    /* Heavy init with live studio splash & progress bar visible */
    if (!skip) {
        render_studio_splash(g_fb_top, g_fb_bot, 31, 35);
        present_both_screens(bg_main, bg_sub);
    }
    wavetables_init();

    if (!skip) {
        render_studio_splash(g_fb_top, g_fb_bot, 31, 65);
        present_both_screens(bg_main, bg_sub);
    }
    synth_init(&g_synth);
    ui_init(&g_ui);

    if (!skip) {
        render_studio_splash(g_fb_top, g_fb_bot, 31, 85);
        present_both_screens(bg_main, bg_sub);
    }
    if (fatInitDefault()) {
        bank_load_sd(&g_synth.bank);
    }

    if (!skip) {
        render_studio_splash(g_fb_top, g_fb_bot, 31, 100);
        present_both_screens(bg_main, bg_sub);
    }

    /* Hold crisp Level Beat logo (~1.0s, skippable anytime) */
    for (int f = 0; f < 62 && !skip; f++) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & (KEY_A | KEY_B | KEY_START | KEY_TOUCH)) skip = true;
    }

    /* Clean studio fade-out (14 frames) */
    for (int f = 13; f >= 0 && !skip; f--) {
        uint8_t br = (uint8_t)((f * 31) / 13);
        render_studio_splash(g_fb_top, g_fb_bot, br, 100);
        present_both_screens(bg_main, bg_sub);
    }
}

static void clean_exit_hardware(void) {
    g_shutting_down = true;
    synth_all_notes_off(&g_synth);

    while (dmaBusy(3)) {}
    for (int i = 0; i < 2; i++) swiWaitForVBlank();

    mmStreamClose();
    timerStop(0);
    irqDisable(IRQ_TIMER0);

    for (int i = 0; i < 8; i++) swiWaitForVBlank();

    soundDisable();

    for (int i = 0; i < 4; i++) swiWaitForVBlank();

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if ((keysHeld() & (KEY_START | KEY_SELECT)) == 0) break;
    }

    while (dmaBusy(0) || dmaBusy(1) || dmaBusy(2) || dmaBusy(3)) {}

    videoSetMode(0);
    videoSetModeSub(0);
    vramSetPrimaryBanks(VRAM_A_LCD, VRAM_B_LCD, VRAM_C_LCD, VRAM_D_LCD);
    DC_FlushAll();
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    defaultExceptionHandler();

    if (isDSiMode()) {
        setCpuClock(true);
    }

    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);

    vramSetPrimaryBanks(VRAM_A_MAIN_BG_0x06000000, VRAM_B_LCD,
                        VRAM_C_SUB_BG_0x06200000, VRAM_D_LCD);

    int bg_main = bgInit(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int bg_sub  = bgInitSub(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    lcdMainOnTop();

    /* Level Beat Studio Splash + Full Initialization */
    run_levelbeat_intro(bg_main, bg_sub);

    /* Initial full render of Retro Synth UI Top & Bottom screens */
    render_top_screen(g_fb_top, &g_ui, &g_synth);
    render_bottom_screen(g_fb_bot, &g_ui, &g_synth);
    present_both_screens(bg_main, bg_sub);

    uint32_t prev_chrome_hash = compute_top_chrome_hash(&g_ui, &g_synth);
    uint32_t prev_bot_hash    = compute_bottom_hash(&g_ui, &g_synth);

    /* Manual Maxmod streaming: 2048 frames (~92 ms buffer) with zero IRQ interference */
    mmInitNoSoundbank();

    mm_stream stream = {
        .sampling_rate = ECTO_SAMPLE_RATE,
        .buffer_length = 2048,
        .callback      = audio_stream_callback,
        .format        = MM_STREAM_16BIT_STEREO,
        .timer         = MM_TIMER0,
        .manual        = true
    };
    mmStreamOpen(&stream);
    mmStreamUpdate();

    uint32_t frame_cnt = 0;
    bool pending_top_dma = false;
    bool pending_bot_dma = false;

    while (1) {
        swiWaitForVBlank();

        if (pending_top_dma) {
            while (dmaBusy(3)) {}
            dmaCopyWordsAsynch(3, g_fb_top, bgGetGfxPtr(bg_main), sizeof(g_fb_top));
            pending_top_dma = false;
        }
        if (pending_bot_dma) {
            while (dmaBusy(3)) {}
            dmaCopyWordsAsynch(3, g_fb_bot, bgGetGfxPtr(bg_sub), sizeof(g_fb_bot));
            pending_bot_dma = false;
        }

        /* 1. Service audio FIRST right after VBlank */
        mmStreamUpdate();

        /* 2. Poll physical keys + stylus touch */
        scanKeys();
        uint32_t k_down = keysDown();
        uint32_t k_held = keysHeld();

        if ((k_held & KEY_SELECT) && (k_down & KEY_START)) {
            break;
        }

        touchPosition touch;
        touchRead(&touch);
        bool touching = ((k_held & KEY_TOUCH) != 0);

        ui_update(&g_ui, &g_synth, k_down, k_held, touching, touch.px, touch.py);

        /* 3. Dirty-flag Top Chrome + 30 FPS Inner LCD */
        uint32_t chrome_hash = compute_top_chrome_hash(&g_ui, &g_synth);
        if (chrome_hash != prev_chrome_hash) {
            while (dmaBusy(3)) {}
            render_top_screen(g_fb_top, &g_ui, &g_synth);
            DC_FlushRange(g_fb_top, sizeof(g_fb_top));
            prev_chrome_hash = chrome_hash;
            pending_top_dma = true;
        } else if ((frame_cnt & 1u) == 0) {
            while (dmaBusy(3)) {}
            render_top_lcd(g_fb_top, &g_ui, &g_synth);
            DC_FlushRange(&g_fb_top[27 * SCREEN_W], 114 * SCREEN_W * 2);
            pending_top_dma = true;
        }

        /* 4. Dirty-flag Bottom Touch Deck */
        uint32_t bot_hash = compute_bottom_hash(&g_ui, &g_synth);
        if (bot_hash != prev_bot_hash) {
            while (dmaBusy(3)) {}
            render_bottom_screen(g_fb_bot, &g_ui, &g_synth);
            DC_FlushRange(g_fb_bot, sizeof(g_fb_bot));
            prev_bot_hash = bot_hash;
            pending_bot_dma = true;
        }

        /* 5. Second audio refill opportunity before next VBlank */
        mmStreamUpdate();
        frame_cnt++;
    }

    clean_exit_hardware();

    if (__system_bootstub->bootsig == BOOTSIG) {
        return 0;
    }
    if (isDSiMode()) {
        systemReboot();
        while (1) swiWaitForVBlank();
    }
    return 0;
}
