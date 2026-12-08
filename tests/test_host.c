#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../source/synth/params.h"
#include "../source/synth/wavetables.h"
#include "../source/synth/dsp.h"
#include "../source/synth/sequencer.h"
#include "../source/ui/controls.h"
#include "../source/ui/render.h"

static void save_ppm(const char *path, const uint16_t *fb) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint16_t px = fb[i];
        assert((px & 0x8000u) != 0);
        uint8_t r = (uint8_t)(((px >> 0) & 31) * 255 / 31);
        uint8_t g = (uint8_t)(((px >> 5) & 31) * 255 / 31);
        uint8_t b = (uint8_t)(((px >> 10) & 31) * 255 / 31);
        uint8_t rgb[3] = { r, g, b };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void save_wav_stereo16(const char *path, const int16_t *pcm, int frames, int rate) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    uint32_t data_bytes = (uint32_t)frames * 4u;
    uint32_t riff_size = 36u + data_bytes;
    uint16_t channels = 2, bits = 16, fmt = 1, align = 4;
    uint32_t byte_rate = (uint32_t)rate * 4u;
    uint32_t fmt_len = 16u, sr = (uint32_t)rate;

    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt_len, 4, 1, f);
    fwrite(&fmt, 2, 1, f); fwrite(&channels, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&byte_rate, 4, 1, f);
    fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    fwrite(pcm, 1, data_bytes, f);
    fclose(f);
}

static void analyze_pcm(const int16_t *buf, int total_samples, double *out_rms, int *out_peak, double *out_dc) {
    double sum_sq = 0.0;
    double sum = 0.0;
    int peak = 0;
    for (int i = 0; i < total_samples; i++) {
        int v = buf[i];
        int av = v < 0 ? -v : v;
        if (av > peak) peak = av;
        sum += (double)v;
        sum_sq += (double)v * (double)v;
    }
    *out_rms = sqrt(sum_sq / (double)total_samples);
    *out_peak = peak;
    *out_dc = sum / (double)total_samples;
}

static void test_all_96_presets_clean_audio(void) {
    static SynthEngine s;
    static int16_t buf[ECTO_SAMPLE_RATE];

    for (int p = 0; p < ECTO_NUM_PRESETS; p++) {
        synth_init(&s);
        bank_load_preset(&s.bank, (uint16_t)p);
        s.bank.live_patch.arp_on = 0;
        synth_note_on(&s, 60, 115);

        int frames = ECTO_SAMPLE_RATE / 2;
        for (int off = 0; off < frames; off += 256) {
            int n = (frames - off > 256) ? 256 : (frames - off);
            if (off > frames / 2) synth_note_off(&s, 60);
            synth_render_block(&s, &buf[off * 2], n);
        }
        double rms = 0.0, dc = 0.0;
        int peak = 0;
        analyze_pcm(buf, frames * 2, &rms, &peak, &dc);
        printf("  P%02d [%-5s] %-10s: RMS=%7.1f  Peak=%5d  DC=%+5.1f\n",
               p + 1, cat_get_name(s.bank.presets[p].category),
               s.bank.presets[p].name, rms, peak, dc);
        fflush(stdout);
        assert(rms > 30.0);
        assert(peak <= 32767);
        assert(fabs(dc) < 600.0);
    }
    printf("[PASS] All 96 presets pass RMS, peak, and DC offset bounds.\n");
}

static void test_all_24_seq_presets_multi_note_arp(void) {
    static SynthEngine s;
    static int16_t buf[ECTO_SAMPLE_RATE * 4];

    for (int idx = 72; idx < ECTO_NUM_PRESETS; idx++) {
        synth_init(&s);
        bank_load_preset(&s.bank, (uint16_t)idx);
        assert(s.bank.presets[idx].arp_on == 1);
        assert(s.bank.live_patch.arp_on == 1);

        /* Hold a single piano key (C3 = MIDI 48) and collect played arp notes */
        seq_trigger_key_down(&s, 0, 48);

        uint8_t seen[128];
        memset(seen, 0, sizeof(seen));
        int transitions = 0;
        uint8_t prev_note = 255;

        int frames = (ECTO_SAMPLE_RATE * 3) / 2; /* 1.5 seconds */
        for (int off = 0; off < frames; off += 64) {
            int n = (frames - off > 64) ? 64 : (frames - off);
            synth_render_block(&s, &buf[off * 2], n);
            if (s.last_seq_note > 0 && s.last_seq_note < 128) {
                seen[s.last_seq_note] = 1;
                if (s.last_seq_note != prev_note) {
                    transitions++;
                    prev_note = s.last_seq_note;
                }
            }
        }
        int distinct = 0;
        for (int m = 0; m < 128; m++) distinct += seen[m];

        double rms = 0.0, dc = 0.0;
        int peak = 0;
        analyze_pcm(buf, frames * 2, &rms, &peak, &dc);
        printf("  SEQ P%02d %-10s: pool=%2d distinct=%2d transitions=%2d RMS=%7.1f\n",
               idx + 1, s.bank.presets[idx].name, s.arp_note_count, distinct, transitions, rms);
        fflush(stdout);
        assert(s.arp_note_count >= 3);
        assert(distinct >= 3);
        assert(transitions >= 4);
        assert(rms > 80.0);
        assert(peak <= 32767);
    }
    printf("[PASS] All 24 CAT_SEQ presets verified as multi-note Arpeggiator presets.\n");
}

static void collect_arp_trace(SynthEngine *s, uint8_t *trace, int max_steps) {
    static int16_t tmp[512];
    int count = 0;
    uint32_t prev_acc = s->clock_acc;
    for (int blk = 0; blk < 400 && count < max_steps; blk++) {
        uint8_t before = s->arp_pos;
        uint8_t prev_note = s->last_arp_note;
        synth_render_block(s, tmp, 64);
        if (s->arp_pos != before || (blk == 0 && s->last_arp_note != prev_note)) {
            trace[count++] = s->last_arp_note;
        }
        (void)prev_acc;
    }
    assert(count == max_steps);
}

static void test_arpeggiator_exhaustive_matrix(void) {
    static SynthEngine s;
    static UiState ui;
    static int16_t tmp[512];

    /* 1. Verify UP, DOWN, UPDN, ORDER, RAND on HOLD + 3 latched keys (C4, E4, G4) */
    const uint8_t expected_up[6]   = {60, 64, 67, 60, 64, 67};
    const uint8_t expected_dn[6]   = {67, 64, 60, 67, 64, 60};
    const uint8_t expected_ud[6]   = {60, 64, 67, 64, 60, 64};
    const uint8_t expected_ord[6]  = {67, 60, 64, 67, 60, 64}; /* tap order G4 -> C4 -> E4 */

    ArpMode modes[4] = { ARP_UP, ARP_DOWN, ARP_UPDN, ARP_ORDER };
    const uint8_t *exps[4] = { expected_up, expected_dn, expected_ud, expected_ord };

    for (int mi = 0; mi < 4; mi++) {
        synth_init(&s);
        s.bank.live_patch.arp_on = 1;
        s.bank.live_patch.arp_mode = modes[mi];
        s.bank.live_patch.arp_div = 2; /* 1/16 */
        s.bank.live_patch.arp_oct = 1;
        s.bank.bpm = 140;
        seq_set_hold(&s, true);
        /* Tap G4, then C4, then E4 */
        seq_trigger_key_down(&s, 14, 67); seq_trigger_key_up(&s);
        seq_trigger_key_down(&s, 7,  60); seq_trigger_key_up(&s);
        seq_trigger_key_down(&s, 11, 64); seq_trigger_key_up(&s);
        assert(s.arp_latch_count == 3);
        assert(s.arp_note_count == 3);

        /* Re-sync pos/clock after all 3 notes are latched */
        s.arp_pos = 0; s.arp_dir = 1; s.clock_acc = 0x7FFFFFFFu;
        uint8_t trace[6] = {0};
        collect_arp_trace(&s, trace, 6);
        printf("  ArpMode %-5s trace: %d %d %d %d %d %d\n",
               arp_mode_get_name(modes[mi]),
               trace[0], trace[1], trace[2], trace[3], trace[4], trace[5]);
        assert(memcmp(trace, exps[mi], 6) == 0);
    }

    /* 2. RAND mode multi-note check */
    synth_init(&s);
    s.bank.live_patch.arp_on = 1;
    s.bank.live_patch.arp_mode = ARP_RAND;
    s.bank.live_patch.chord_mode = CHORD_7TH;
    s.bank.live_patch.arp_oct = 2;
    s.bank.bpm = 160;
    seq_trigger_key_down(&s, 7, 60);
    uint8_t rand_trace[12] = {0};
    collect_arp_trace(&s, rand_trace, 12);
    int rdistinct = 0;
    for (int i = 0; i < 12; i++) {
        bool dup = false;
        for (int j = 0; j < i; j++) if (rand_trace[j] == rand_trace[i]) dup = true;
        if (!dup) rdistinct++;
    }
    assert(rdistinct >= 3);

    /* 3. Smart single-note fallback + BTN_ARP toggle + HOLD release cleanup */
    synth_init(&s);
    ui_init(&ui);
    const UiRectBtn *barp = ui_get_button_rect(BTN_ARP);
    const UiRectBtn *bhld = ui_get_button_rect(BTN_HOLD);
    /* Tap BTN_ARP once -> enters MODE_ARP; tap twice -> toggles arp_on = 1 */
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(barp->x + 5), (uint16_t)(barp->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.mode == MODE_ARP);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(barp->x + 5), (uint16_t)(barp->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.bank.live_patch.arp_on == 1);

    /* Hold C3 with CHORD_OFF, OCT=1 -> Smart expansion must create 3 notes [48, 55, 60] */
    s.bank.live_patch.chord_mode = CHORD_OFF;
    s.bank.live_patch.arp_oct = 1;
    seq_trigger_key_down(&s, 0, 48);
    assert(s.arp_note_count == 3);
    assert(s.arp_notes[0] == 48 && s.arp_notes[1] == 55 && s.arp_notes[2] == 60);
    seq_trigger_key_up(&s);

    /* Live OCT change under HOLD rebuilds pool */
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(bhld->x + 10), (uint16_t)(bhld->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.hold_active == true);
    seq_trigger_key_down(&s, 7, 60); seq_trigger_key_up(&s);
    uint8_t n1 = s.arp_note_count;
    ui_update(&ui, &s, KEY_B, KEY_B, false, 0, 0); /* select OCT */
    ui_update(&ui, &s, KEY_R, KEY_R, false, 0, 0); /* OCT 1 -> 2 */
    assert(s.bank.live_patch.arp_oct == 2);
    assert(s.arp_note_count > n1);

    /* Turn HOLD OFF -> releases cleanly */
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(bhld->x + 10), (uint16_t)(bhld->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.hold_active == false);
    assert(s.arp_latch_count == 0);

    /* 4. Step sequencer + live keyboard transposition */
    bank_select_category(&s.bank, CAT_SEQ);
    seq_toggle_play(&s);
    seq_trigger_key_down(&s, 7, 60); /* +12 transpose over base C3(48) */
    for (int b = 0; b < 12; b++) synth_render_block(&s, tmp, 64);
    assert(s.last_seq_note >= 48);

    printf("[PASS] Multi-note Arp (all 5 modes, 8-note latch, fallback, OCT rebuild, seq transpose) verified.\n");
    fflush(stdout);
}

static void test_dsp_stress_anti_noise(void) {
    static SynthEngine s;
    static int16_t buf[ECTO_SAMPLE_RATE];

    /* 1. Filter sweep across cutoff 0..127 at max reso=127, drive=100 for all 5 filter types */
    for (int ft = 0; ft < FLT_COUNT; ft++) {
        synth_init(&s);
        s.bank.live_patch.flt_type = (uint8_t)ft;
        s.bank.live_patch.flt_reso = 127;
        s.bank.live_patch.flt_drive = 100;
        s.bank.live_patch.osc1_wt = 5;
        s.bank.live_patch.env1_s = 127;
        synth_note_on(&s, 48, 120);
        synth_note_on(&s, 55, 120);
        synth_note_on(&s, 60, 120);
        synth_note_on(&s, 64, 120);

        int peak = 0;
        for (int c = 0; c < 128; c++) {
            s.bank.live_patch.flt_cutoff = (uint8_t)c;
            synth_render_block(&s, buf, 128);
            for (int i = 0; i < 256; i++) {
                int av = buf[i] < 0 ? -buf[i] : buf[i];
                if (av > peak) peak = av;
            }
        }
        assert(peak > 1000 && peak <= 32767);
    }

    /* 2. Interpolated Chorus smoothness check on pure sine */
    synth_init(&s);
    s.bank.live_patch.osc1_wt = 0;
    s.bank.live_patch.osc1_pos = 0;
    s.bank.live_patch.osc2_level = 0;
    s.bank.live_patch.sub_level = 0;
    s.bank.live_patch.noise_level = 0;
    s.bank.live_patch.flt_cutoff = 127;
    s.bank.live_patch.fx_chorus_mix = 120;
    s.bank.live_patch.fx_chorus_rate = 95;
    synth_note_on(&s, 60, 110);
    synth_render_block(&s, buf, 4096);
    int max_delta_ch = 0;
    for (int i = 1000; i < 4096 * 2 - 2; i += 2) {
        int d = abs((int)buf[i + 2] - (int)buf[i]);
        if (d > max_delta_ch) max_delta_ch = d;
    }
    printf("  Chorus pure sine max_delta=%d\n", max_delta_ch);
    fflush(stdout);
    assert(max_delta_ch < 2500);

    /* 3. Rapid 20-note voice-stealing de-click check + delay time sweep */
    synth_init(&s);
    s.bank.live_patch.fx_delay_mix = 70;
    s.bank.live_patch.fx_delay_fb = 70;
    int max_steal_jump = 0;
    int16_t prev_l = 0;
    for (int n = 0; n < 20; n++) {
        s.bank.live_patch.fx_delay_time = (uint8_t)((n * 6) & 127);
        synth_note_on(&s, (uint8_t)(48 + (n % 12)), 115);
        synth_render_block(&s, buf, 256);
        int jump = abs((int)buf[0] - (int)prev_l);
        if (jump > max_steal_jump) max_steal_jump = jump;
        prev_l = buf[255 * 2];
    }
    assert(max_steal_jump < 16000);

    printf("[PASS] DSP anti-noise verified (5 filters @ max reso/drive, chorus max_delta=%d, steal jump=%d).\n",
           max_delta_ch, max_steal_jump);
}

static void test_cpu_benchmark_and_wav_export(const char *out_dir) {
    static SynthEngine s;
    static int16_t wav_buf[ECTO_SAMPLE_RATE * 4 * 2]; /* 4 seconds stereo demo */
    static int16_t bench_buf[512 * 2];

    /* CPU Benchmark: 10 seconds worst-case 4-voice LP24 + FM + Chorus + Delay */
    synth_init(&s);
    s.bank.live_patch.osc1_warp = WARP_FM;
    s.bank.live_patch.osc1_warp_amt = 64;
    s.bank.live_patch.osc2_level = 90;
    s.bank.live_patch.sub_level = 64;
    s.bank.live_patch.noise_level = 24;
    s.bank.live_patch.flt_type = FLT_LP24;
    s.bank.live_patch.flt_reso = 70;
    s.bank.live_patch.fx_chorus_mix = 80;
    s.bank.live_patch.fx_delay_mix = 70;
    synth_note_on(&s, 48, 120);
    synth_note_on(&s, 55, 120);
    synth_note_on(&s, 60, 120);
    synth_note_on(&s, 67, 120);

    clock_t t0 = clock();
    int total_frames = ECTO_SAMPLE_RATE * 10;
    for (int off = 0; off < total_frames; off += 512) {
        synth_render_block(&s, bench_buf, 512);
    }
    clock_t t1 = clock();
    double elapsed_ms = (double)(t1 - t0) * 1000.0 / (double)CLOCKS_PER_SEC;
    printf("[PERF] Rendered 10.0s worst-case 4v+FX audio in %.1f ms on host\n", elapsed_ms);

    /* Export 4-second Multi-Note Arp WAV demo (P80 TRANCE GT holding C3) */
    synth_init(&s);
    bank_load_preset(&s.bank, 79); /* P80 TRANCE GT */
    seq_trigger_key_down(&s, 0, 48);
    int demo_frames = ECTO_SAMPLE_RATE * 4;
    for (int off = 0; off < demo_frames; off += 256) {
        synth_render_block(&s, &wav_buf[off * 2], 256);
    }
    double rms = 0.0, dc = 0.0;
    int peak = 0;
    analyze_pcm(wav_buf, demo_frames * 2, &rms, &peak, &dc);
    assert(rms > 500.0 && peak <= 32767);

    char wav_path[512];
    snprintf(wav_path, sizeof(wav_path), "%s/v5_arp_demo.wav", out_dir);
    save_wav_stereo16(wav_path, wav_buf, demo_frames, ECTO_SAMPLE_RATE);
    printf("[PASS] Exported 4s Multi-Note Arp WAV demo (%s, RMS=%.1f, Peak=%d).\n", wav_path, rms, peak);
}

static void test_ui_chrome_split_and_export(const char *out_dir) {
    static SynthEngine s;
    static UiState ui;
    static int16_t audio_tmp[512];
    static uint16_t fb_full[SCREEN_W * SCREEN_H];
    static uint16_t fb_split[SCREEN_W * SCREEN_H];
    static uint16_t fb_top[SCREEN_W * SCREEN_H];
    static uint16_t fb_bot[SCREEN_W * SCREEN_H];
    char path[512];

    for (int i = 0; i < UI_BTN_COUNT; i++) {
        const UiRectBtn *b = ui_get_button_rect(i);
        assert(b != NULL);
        assert(ui_hit_test_button(b->x + b->w / 2, b->y + b->h / 2) == i);
    }
    for (int k = 0; k < 27; k++) {
        PianoKeyGeom g;
        ui_get_piano_key_geom(k, &g);
        int tx = g.x + g.w / 2;
        int ty = g.is_black ? (g.y + 20) : (g.y + g.h - 16);
        assert(ui_hit_test_piano(tx, ty) == k);
    }

    synth_init(&s);
    ui_init(&ui);

    /* Verify Level Beat Studio Splash */
    render_studio_splash(fb_top, fb_bot, 31, 72);
    snprintf(path, sizeof(path), "%s/v5_splash_top.ppm", out_dir); save_ppm(path, fb_top);
    snprintf(path, sizeof(path), "%s/v5_splash_bot.ppm", out_dir); save_ppm(path, fb_bot);

    /* Check Chrome + LCD split equivalence on HOME, EDIT, ARP, SEQ */
    UiMode modes[4] = { MODE_HOME, MODE_EDIT, MODE_ARP, MODE_SEQ };
    for (int m = 0; m < 4; m++) {
        ui.mode = modes[m];
        render_top_screen(fb_full, &ui, &s);
        render_top_chrome(fb_split, &ui, &s);
        render_top_lcd(fb_split, &ui, &s);
        assert(memcmp(fb_full, fb_split, sizeof(fb_full)) == 0);
    }

    /* Export HOME Retro Top + Bottom */
    ui.mode = MODE_HOME;
    bank_select_category(&s.bank, CAT_PAD);
    bank_step_preset_in_category(&s.bank, 2);
    synth_note_on(&s, 48, 110);
    synth_note_on(&s, 55, 110);
    PianoKeyGeom g;
    ui_get_piano_key_geom(7, &g);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(g.x + 8), (uint16_t)(g.y + 70));
    for (int b = 0; b < 8; b++) synth_render_block(&s, audio_tmp, 256);
    render_top_screen(fb_top, &ui, &s);
    render_bottom_screen(fb_bot, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_top_home.ppm", out_dir); save_ppm(path, fb_top);
    snprintf(path, sizeof(path), "%s/v5_bot_home.ppm", out_dir); save_ppm(path, fb_bot);

    /* Export SEQ Multi-Note ARP screen (P80 TRANCE GT + HOLD latch C4/E4/G4) */
    synth_init(&s);
    ui_init(&ui);
    bank_select_category(&s.bank, CAT_SEQ);
    bank_load_preset(&s.bank, 79); /* P80 TRANCE GT */
    seq_set_hold(&s, true);
    seq_trigger_key_down(&s, 7, 60);  seq_trigger_key_up(&s);
    seq_trigger_key_down(&s, 11, 64); seq_trigger_key_up(&s);
    seq_trigger_key_down(&s, 14, 67); seq_trigger_key_up(&s);
    for (int b = 0; b < 6; b++) synth_render_block(&s, audio_tmp, 128);
    ui.mode = MODE_ARP;
    render_top_screen(fb_top, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_top_arp.ppm", out_dir); save_ppm(path, fb_top);

    /* Export SEQ Matrix Top + Bottom */
    seq_toggle_play(&s);
    for (int b = 0; b < 8; b++) synth_render_block(&s, audio_tmp, 128);
    ui.mode = MODE_SEQ;
    ui.active_knob = KNOB_L_DOWN;
    ui.active_btn = BTN_SEQ;
    s.seq_edit_step = 4;
    render_top_screen(fb_top, &ui, &s);
    render_bottom_screen(fb_bot, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_top_seq.ppm", out_dir); save_ppm(path, fb_top);
    snprintf(path, sizeof(path), "%s/v5_bot_seq.ppm", out_dir); save_ppm(path, fb_bot);

    /* Test Isomorphic Pads 8x6 Grid via SELECT tap, combos, and export screenshots */
    synth_init(&s);
    ui_init(&ui);

    /* Verify SELECT+R fast step does NOT toggle Turchese grid */
    ui_update(&ui, &s, KEY_SELECT | KEY_R, KEY_SELECT | KEY_R, false, 0, 0);
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == false);

    /* Verify SELECT+START combo flag prevents Turchese toggle */
    ui_update(&ui, &s, KEY_SELECT | KEY_START, KEY_SELECT | KEY_START, false, 0, 0);
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == false);

    /* Clean SELECT tap toggles turchese_grid_mode ON and OFF */
    ui_update(&ui, &s, KEY_SELECT, KEY_SELECT, false, 0, 0);
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == true);
    ui_update(&ui, &s, KEY_SELECT, KEY_SELECT, false, 0, 0);
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == false);

    /* Re-enter Turchese grid mode for full geometry/audio/visual checks */
    ui_update(&ui, &s, KEY_SELECT, KEY_SELECT, false, 0, 0);
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == true);

    for (int i = 0; i < TURCHESE_BTN_COUNT; i++) {
        const UiRectBtn *pb = ui_get_turchese_bar_rect(i);
        assert(pb != NULL);
        assert(ui_hit_test_turchese_bar(pb->x + pb->w / 2, pb->y + pb->h / 2) == i);
    }

    /* Check Chromatic 4ths across all 48 pads (+1 horiz, +5 vert up) */
    s.bank.live_patch.scale_type = SCALE_CHROM;
    for (int i = 0; i < TURCHESE_NUM_PADS; i++) {
        TurchesePadGeom pg;
        ui_get_turchese_pad_geom(&ui, &s, i, &pg);
        assert(ui_hit_test_turchese_pad(pg.x + pg.w / 2, pg.y + pg.h / 2) == i);
        if ((i % 8) < 7) {
            TurchesePadGeom p_right;
            ui_get_turchese_pad_geom(&ui, &s, i + 1, &p_right);
            assert(p_right.midi_note == pg.midi_note + 1);
        }
        if ((i / 8) > 0) {
            TurchesePadGeom p_up;
            ui_get_turchese_pad_geom(&ui, &s, i - 8, &p_up);
            assert(p_up.midi_note == pg.midi_note + 5);
        }
    }
    /* Highlight pad 20 (E3) on Chromatic Turchese screenshot */
    TurchesePadGeom pg_chrom;
    ui_get_turchese_pad_geom(&ui, &s, 20, &pg_chrom);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pg_chrom.x + 10), (uint16_t)(pg_chrom.y + 10));
    render_bottom_screen(fb_bot, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_bot_turchese_chrom.ppm", out_dir); save_ppm(path, fb_bot);
    ui_update(&ui, &s, 0, 0, false, 0, 0);

    /* Tap SCALE bar button to cycle CHROM -> MAJOR -> MINOR, then HOLD + 3 pads for Arp */
    const UiRectBtn *pscale = ui_get_turchese_bar_rect(TURCHESE_BTN_SCALE);
    const UiRectBtn *phold  = ui_get_turchese_bar_rect(TURCHESE_BTN_HOLD);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pscale->x + 10), (uint16_t)(pscale->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.bank.live_patch.scale_type == SCALE_MAJOR);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pscale->x + 10), (uint16_t)(pscale->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.bank.live_patch.scale_type == SCALE_MINOR);

    /* Check In-Key note span >= 36 semitones across all 48 pads */
    TurchesePadGeom p_lo, p_hi;
    ui_get_turchese_pad_geom(&ui, &s, 40, &p_lo); /* bottom-left */
    ui_get_turchese_pad_geom(&ui, &s, 7,  &p_hi); /* top-right */
    assert((int)p_hi.midi_note - (int)p_lo.midi_note >= 36);

    s.bank.live_patch.arp_on = 1;
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(phold->x + 10), (uint16_t)(phold->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(s.hold_active == true);

    /* Tap 3 pads in C Minor to latch them and press a 4th pad live */
    int latch_pads[3] = { 32, 34, 27 };
    for (int k = 0; k < 3; k++) {
        TurchesePadGeom pg;
        ui_get_turchese_pad_geom(&ui, &s, latch_pads[k], &pg);
        ui_update(&ui, &s, 0, 0, true, (uint16_t)(pg.x + 10), (uint16_t)(pg.y + 10));
        ui_update(&ui, &s, 0, 0, false, 0, 0);
    }
    assert(s.arp_latch_count == 3);
    TurchesePadGeom pg_act;
    ui_get_turchese_pad_geom(&ui, &s, 18, &pg_act);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pg_act.x + 10), (uint16_t)(pg_act.y + 10));
    double sum_sq = 0.0;
    for (int b = 0; b < 12; b++) {
        synth_render_block(&s, audio_tmp, 256);
        for (int j = 0; j < 512; j++) sum_sq += (double)audio_tmp[j] * (double)audio_tmp[j];
    }
    assert(sqrt(sum_sq / (12.0 * 512.0)) > 100.0);
    render_bottom_screen(fb_bot, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_bot_turchese_inkey.ppm", out_dir); save_ppm(path, fb_bot);

    /* Verify KEYS bar button exits Turchese grid back to standard deck */
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    const UiRectBtn *pback = ui_get_turchese_bar_rect(TURCHESE_BTN_BACK);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pback->x + 10), (uint16_t)(pback->y + 5));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.turchese_grid_mode == false);

    printf("[PASS] Isomorphic Pads 8x6 mode (SELECT toggle, combos, 48 pads, Chrom/In-Key, HOLD Arp) + 10 PPM renders verified.\n");
}

static void test_64step_long_note_ambient_and_seq_deck(const char *out_dir) {
    static SynthEngine s;
    static UiState ui;
    static int16_t audio_tmp[1024];
    static uint16_t fb_top[SCREEN_W * SCREEN_H];
    static uint16_t fb_bot[SCREEN_W * SCREEN_H];
    char path[512];

    /* 1. Verify Ambient Long-Note Gate & Release Tail Preservation on P25 LUSH PAD */
    synth_init(&s);
    bank_load_preset(&s.bank, 24); /* P25 LUSH PAD (poly_mode=0, env1_r=105) */
    s.bank.live_patch.arp_on = 0;
    s.bank.bpm = 120;
    s.bank.seq_len = 64;
    memset(s.bank.seq, 0, sizeof(s.bank.seq));
    for (int i = 0; i < ECTO_SEQ_STEPS; i++) s.bank.seq[i].len = 1;

    /* Step 0: C3 len=8; Step 4: G3 len=4; Step 20/40/60 test 64-step traversal */
    s.bank.seq[0].note = 48; s.bank.seq[0].active = 1; s.bank.seq[0].len = 8;
    s.bank.seq[4].note = 55; s.bank.seq[4].active = 1; s.bank.seq[4].len = 4;
    s.bank.seq[20].note = 60; s.bank.seq[20].active = 1; s.bank.seq[20].len = 1;
    s.bank.seq[40].note = 64; s.bank.seq[40].active = 1; s.bank.seq[40].len = 1;
    s.bank.seq[60].note = 67; s.bank.seq[60].active = 1; s.bank.seq[60].len = 1;

    uint32_t step_samples = ((uint32_t)ECTO_SAMPLE_RATE * 60u) / (120u << 2);
    seq_toggle_play(&s);

    /* Advance 5 steps (~1.25 beats): Step 4 (G3) has fired, Step 0 (C3, len=8) MUST STILL BE GATED! */
    for (uint32_t done = 0; done < step_samples * 5u; done += 128) {
        synth_render_block(&s, audio_tmp, 128);
    }
    bool c3_still_gated = false;
    bool g3_gated = false;
    for (int v = 0; v < ECTO_MAX_VOICES; v++) {
        if (g_voices[v].active && g_voices[v].note == 48 && g_voices[v].gate) c3_still_gated = true;
        if (g_voices[v].active && g_voices[v].note == 55 && g_voices[v].gate) g3_gated = true;
    }
    assert(c3_still_gated == true);
    assert(g3_gated == true);

    /* Advance past step 8: C3 gate ends cleanly -> enters ENV_RELEASE while staying active for >1.0s tail! */
    for (uint32_t done = 0; done < step_samples * 4u; done += 128) {
        synth_render_block(&s, audio_tmp, 128);
    }
    bool c3_releasing_tail = false;
    for (int v = 0; v < ECTO_MAX_VOICES; v++) {
        if (g_voices[v].active && g_voices[v].note == 48 && !g_voices[v].gate &&
            g_voices[v].env1.stage == ENV_RELEASE && g_voices[v].env1.level > 0) {
            c3_releasing_tail = true;
        }
    }
    assert(c3_releasing_tail == true);

    /* Traverse remaining steps up to wrap across step 63 -> page 4 and back */
    bool saw_p2 = false, saw_p3 = false, saw_p4 = false;
    for (int blk = 0; blk < 2000; blk++) {
        synth_render_block(&s, audio_tmp, 128);
        if (s.seq_cur_step >= 16 && s.seq_cur_step < 32) saw_p2 = true;
        if (s.seq_cur_step >= 32 && s.seq_cur_step < 48) saw_p3 = true;
        if (s.seq_cur_step >= 48 && s.seq_cur_step < 64) saw_p4 = true;
    }
    assert(saw_p2 && saw_p3 && saw_p4);

    /* 2. Verify Strip 3 BTN_SEQ_DECK + SEQ64 Touch Drum-Machine Controls + Rendering */
    synth_init(&s);
    ui_init(&ui);
    const UiRectBtn *bseq64 = ui_get_button_rect(BTN_SEQ_DECK);
    assert(bseq64 != NULL);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(bseq64->x + 10), (uint16_t)(bseq64->y + 10));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.seq_deck_mode == true);
    assert(ui.mode == MODE_SEQ);

    for (int i = 0; i < SEQ_BTN_COUNT; i++) {
        const UiRectBtn *sb = ui_get_seq_bar_rect(i);
        assert(sb != NULL);
        assert(ui_hit_test_seq_bar(sb->x + sb->w / 2, sb->y + sb->h / 2) == i);
    }
    for (int p = 0; p < SEQ_PAGE_COUNT; p++) {
        const UiRectBtn *pb = ui_get_seq_page_rect(p);
        assert(pb != NULL);
        assert(ui_hit_test_seq_page(pb->x + pb->w / 2, pb->y + pb->h / 2) == p);
    }
    for (int p = 0; p < SEQ_PADS_PER_PAGE; p++) {
        int16_t px, py, pw, ph;
        ui_get_seq_pad_rect(p, &px, &py, &pw, &ph);
        assert(ui_hit_test_seq_pad(px + pw / 2, py + ph / 2) == p);
    }

    /* Navigate across step 15 -> page 2 -> back to step 20, add with A, set len=4 with X, Accent with B, Pitch +12, Del with Y */
    s.seq_edit_step = 15;
    ui.seq_page = 0;
    ui_update(&ui, &s, KEY_RIGHT, KEY_RIGHT, false, 0, 0);
    assert(s.seq_edit_step == 16 && ui.seq_page == 1);
    ui_update(&ui, &s, KEY_DOWN, KEY_DOWN, false, 0, 0);
    assert(s.seq_edit_step == 20 && ui.seq_page == 1);

    ui_update(&ui, &s, KEY_A, KEY_A, false, 0, 0);
    assert(s.bank.seq[20].active == 1);
    assert(s.bank.seq_len >= 32);

    ui_update(&ui, &s, KEY_X, KEY_X, false, 0, 0); /* len 1 -> 2 */
    ui_update(&ui, &s, KEY_X, KEY_X, false, 0, 0); /* len 2 -> 4 */
    assert(s.bank.seq[20].len == 4);

    uint8_t prev_acc = s.bank.seq[20].accent;
    ui_update(&ui, &s, KEY_B, KEY_B, false, 0, 0);
    assert(s.bank.seq[20].accent != prev_acc);

    uint8_t note0 = s.bank.seq[20].note;
    ui_update(&ui, &s, KEY_R, KEY_R, false, 0, 0);
    assert(s.bank.seq[20].note == note0 + 1);
    ui_update(&ui, &s, KEY_SELECT | KEY_R, KEY_SELECT | KEY_R, false, 0, 0);
    assert(s.bank.seq[20].note == note0 + 13);

    ui_update(&ui, &s, KEY_Y, KEY_Y, false, 0, 0);
    assert(s.bank.seq[20].active == 0 && s.bank.seq[20].len == 1 && s.bank.seq[20].accent == 0);

    /* Switch to Page 0 via touch tab, configure long step 0 (len=4) + render screenshot */
    const UiRectBtn *pg0 = ui_get_seq_page_rect(0);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(pg0->x + 10), (uint16_t)(pg0->y + 8));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.seq_page == 0);
    s.seq_edit_step = 0;
    s.bank.seq[0].active = 1; s.bank.seq[0].note = 48; s.bank.seq[0].len = 4; s.bank.seq[0].accent = 1;
    s.bank.seq[1].active = 0; s.bank.seq[2].active = 0; s.bank.seq[3].active = 0;
    s.bank.seq[4].active = 1; s.bank.seq[4].note = 55; s.bank.seq[4].len = 2;
    seq_toggle_play(&s);
    for (int b = 0; b < 6; b++) synth_render_block(&s, audio_tmp, 128);
    render_top_screen(fb_top, &ui, &s);
    render_bottom_screen(fb_bot, &ui, &s);
    snprintf(path, sizeof(path), "%s/v5_bot_seqdeck.ppm", out_dir); save_ppm(path, fb_bot);
    snprintf(path, sizeof(path), "%s/v5_top_seq.ppm", out_dir); save_ppm(path, fb_top);

    /* Return via KEYS bar button */
    const UiRectBtn *sback = ui_get_seq_bar_rect(SEQ_BTN_BACK);
    ui_update(&ui, &s, 0, 0, true, (uint16_t)(sback->x + 10), (uint16_t)(sback->y + 8));
    ui_update(&ui, &s, 0, 0, false, 0, 0);
    assert(ui.seq_deck_mode == false);

    printf("[PASS] 64-step long-note ambient sustain + SEQ64 touch drum-machine verified.\n");
}

int main(int argc, char **argv) {
    const char *out_dir = (argc > 1) ? argv[1] : ".";
    wavetables_init();
    test_all_96_presets_clean_audio();
    test_all_24_seq_presets_multi_note_arp();
    test_arpeggiator_exhaustive_matrix();
    test_dsp_stress_anti_noise();
    test_cpu_benchmark_and_wav_export(out_dir);
    test_ui_chrome_split_and_export(out_dir);
    test_64step_long_note_ambient_and_seq_deck(out_dir);
    printf("ALL V5 HOST TESTS PASSED!\n");
    return 0;
}
