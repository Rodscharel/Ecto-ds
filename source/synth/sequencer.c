#include "sequencer.h"

static const uint8_t SCALE_MASKS[SCALE_COUNT][12] = {
    /* CHROM   */ {0,1,2,3,4,5,6,7,8,9,10,11},
    /* MAJOR   */ {0,0,2,2,4,5,5,7,7,9,9,11},
    /* MINOR   */ {0,0,2,3,3,5,5,7,8,8,10,10},
    /* DORIAN  */ {0,0,2,3,3,5,5,7,7,9,10,10},
    /* PNT MAJ */ {0,0,2,2,4,4,7,7,7,9,9,9},
    /* PNT MIN */ {0,0,3,3,3,5,5,7,7,10,10,10},
    /* BLUES   */ {0,0,3,3,3,5,6,7,7,10,10,10}
};

static const int8_t CHORD_INTERVALS[CHORD_COUNT][4] = {
    /* OFF   */ {0, -1, -1, -1},
    /* TRIAD */ {0,  4,  7, -1},
    /* 7TH   */ {0,  4,  7, 11},
    /* SUS2  */ {0,  2,  7, -1},
    /* 5TH   */ {0,  7, 12, -1},
    /* OCT   */ {0, 12, -1, -1}
};

uint8_t seq_quantize_note(uint8_t note, uint8_t scale_type, uint8_t scale_root) {
    if (scale_type == SCALE_CHROM || scale_type >= SCALE_COUNT) return note;
    int r = (int)(scale_root % 12);
    int rel = ((int)note - r);
    int oct = rel / 12;
    int deg = rel % 12;
    if (deg < 0) { deg += 12; oct--; }
    int q = oct * 12 + r + SCALE_MASKS[scale_type][deg];
    if (q < 0) q = 0;
    if (q > 127) q = 127;
    return (uint8_t)q;
}

static void build_chord_notes(const SynthPatch *p, uint8_t base_note, uint8_t *out_notes, uint8_t *out_cnt) {
    uint8_t root_q = seq_quantize_note(base_note, p->scale_type, p->scale_root);
    uint8_t cm = p->chord_mode % CHORD_COUNT;
    uint8_t cnt = 0;

    for (int i = 0; i < 4; i++) {
        int8_t iv = CHORD_INTERVALS[cm][i];
        if (iv < 0) break;
        int n = (int)root_q + (int)iv;
        if (p->scale_type != SCALE_CHROM && i > 0) {
            n = seq_quantize_note((uint8_t)(n > 127 ? 127 : n), p->scale_type, p->scale_root);
        }
        if (n >= 0 && n <= 127) {
            out_notes[cnt++] = (uint8_t)n;
        }
    }
    if (cnt == 0) out_notes[cnt++] = root_q;
    *out_cnt = cnt;
}

static void play_chord_now(SynthEngine *s, const SynthPatch *p, uint8_t base_note, uint8_t vel, uint32_t gate_samples) {
    uint8_t notes[4];
    uint8_t cnt = 0;
    build_chord_notes(p, base_note, notes, &cnt);
    for (uint8_t i = 0; i < cnt; i++) {
        int vi = synth_note_on(s, notes[i], vel);
        if (gate_samples > 0u && vi >= 0 && vi < SHRUB_MAX_VOICES) {
            s->voice_gate_left[vi] = gate_samples;
        }
    }
}

void seq_rebuild_arp_pool(SynthEngine *s) {
    const SynthPatch *p = &s->bank.live_patch;
    bool has_source = (s->arp_latch_count > 0) || (s->held_key_idx >= 0) || s->hold_active;
    if (!has_source || s->held_base_note == 0) {
        if (s->arp_latch_count == 0 && s->held_key_idx < 0) {
            s->arp_note_count = 0;
            return;
        }
    }

    uint8_t base_pool[8];
    uint8_t base_cnt = 0;
    uint8_t octs = p->arp_oct < 1 ? 1 : (p->arp_oct > 3 ? 3 : p->arp_oct);

    if (s->hold_active && s->arp_latch_count >= 2) {
        /* Multi-note latched keys from HOLD mode */
        base_cnt = s->arp_latch_count > 8 ? 8 : s->arp_latch_count;
        for (uint8_t i = 0; i < base_cnt; i++) {
            base_pool[i] = s->arp_latch_notes[i];
        }
        if (p->arp_mode != ARP_ORDER) {
            for (uint8_t i = 0; i < base_cnt; i++) {
                for (uint8_t j = (uint8_t)(i + 1u); j < base_cnt; j++) {
                    if (base_pool[j] < base_pool[i]) {
                        uint8_t tmp = base_pool[i];
                        base_pool[i] = base_pool[j];
                        base_pool[j] = tmp;
                    }
                }
            }
        }
    } else {
        uint8_t root = (s->hold_active && s->arp_latch_count == 1)
                       ? s->arp_latch_notes[0]
                       : s->held_base_note;
        if (root == 0) root = 48;
        build_chord_notes(p, root, base_pool, &base_cnt);
    }

    /* Smart Multi-Note Expansion: if ARP is ON with 1 key held and CHORD=OFF,
     * expand root+fifth dyad across octaves (plus octave on OCT=1) so increasing
     * OCT always expands smoothly and never shrinks the arp pool. */
    if (p->arp_on && base_cnt == 1 && p->chord_mode == CHORD_OFF) {
        uint8_t root = base_pool[0];
        uint8_t fifth = (uint8_t)(root + 7 <= 127 ? root + 7 : root);
        if (p->scale_type != SCALE_CHROM) {
            fifth = seq_quantize_note(fifth, p->scale_type, p->scale_root);
        }
        if (fifth != root) base_pool[base_cnt++] = fifth;
    }

    uint8_t acnt = 0;
    for (uint8_t o = 0; o < octs && acnt < 16; o++) {
        for (uint8_t c = 0; c < base_cnt && acnt < 16; c++) {
            int n = (int)base_pool[c] + (int)o * 12;
            if (n <= 127) {
                bool dup = false;
                for (uint8_t k = 0; k < acnt; k++) {
                    if (s->arp_notes[k] == (uint8_t)n) { dup = true; break; }
                }
                if (!dup) s->arp_notes[acnt++] = (uint8_t)n;
            }
        }
    }
    if (p->arp_on && octs == 1 && p->chord_mode == CHORD_OFF && acnt == 2 && acnt < 16) {
        int oct_up = (int)s->arp_notes[0] + 12;
        if (oct_up <= 127) s->arp_notes[acnt++] = (uint8_t)oct_up;
    }

    s->arp_note_count = acnt;
    if (acnt > 0) {
        s->arp_pos = (uint8_t)(s->arp_pos % acnt);
    } else {
        s->arp_pos = 0;
    }
}

void seq_trigger_key_down(SynthEngine *s, int8_t key_idx, uint8_t midi_note) {
    const SynthPatch *p = &s->bank.live_patch;
    uint8_t qnote = seq_quantize_note(midi_note, p->scale_type, p->scale_root);

    if (s->seq_rec_arm) {
        uint8_t slen = s->bank.seq_len;
        if (slen < 1 || slen > SHRUB_SEQ_STEPS) slen = 16;
        uint8_t st = s->seq_edit_step % slen;
        s->bank.seq[st].note = qnote;
        s->bank.seq[st].active = 1;
        s->bank.seq[st].chord = (p->chord_mode != CHORD_OFF) ? 1 : 0;
        if (s->bank.seq[st].len < 1u || s->bank.seq[st].len > SHRUB_SEQ_STEPS) {
            s->bank.seq[st].len = 1u;
        }
        s->seq_edit_step = (uint8_t)((st + 1u) % slen);
    }

    /* If step sequencer is playing and NOT recording: allow live keyboard transpose */
    if (s->seq_playing && !s->seq_rec_arm) {
        s->held_key_idx = key_idx;
        s->held_base_note = qnote;
        return;
    }

    if (p->arp_on) {
        bool was_idle = (s->held_key_idx < 0 && s->arp_latch_count == 0);
        s->held_key_idx = key_idx;
        s->held_base_note = qnote;

        if (s->hold_active) {
            /* Toggle/Append note inside 8-note Arp Latch Pool */
            int found = -1;
            for (int i = 0; i < (int)s->arp_latch_count; i++) {
                if (s->arp_latch_notes[i] == qnote) { found = i; break; }
            }
            if (found >= 0) {
                if (s->arp_latch_count > 1) {
                    for (int i = found; i < (int)s->arp_latch_count - 1; i++) {
                        s->arp_latch_notes[i] = s->arp_latch_notes[i + 1];
                    }
                    s->arp_latch_count--;
                }
            } else {
                if (s->arp_latch_count < 8) {
                    s->arp_latch_notes[s->arp_latch_count++] = qnote;
                } else {
                    for (int i = 0; i < 7; i++) {
                        s->arp_latch_notes[i] = s->arp_latch_notes[i + 1];
                    }
                    s->arp_latch_notes[7] = qnote;
                }
            }
        } else {
            s->arp_latch_count = 0;
        }

        seq_rebuild_arp_pool(s);
        if (was_idle || !s->hold_active) {
            s->arp_pos = 0;
            s->arp_dir = 1;
            s->clock_acc = 0x7FFFFFFFu; /* Fire first step immediately! */
        }
        return;
    }

    /* Standard Non-Arp Poly/Chord play */
    if (s->held_key_idx >= 0 && !s->hold_active) {
        synth_all_notes_off(s);
    }
    s->held_key_idx = key_idx;
    s->held_base_note = qnote;
    if (s->hold_active) synth_all_notes_off(s);
    play_chord_now(s, p, qnote, 112, 0u);
}

void seq_trigger_key_up(SynthEngine *s) {
    s->held_key_idx = -1;
    if (s->hold_active) return;

    const SynthPatch *p = &s->bank.live_patch;
    if (!s->seq_playing) {
        synth_all_notes_off(s);
        if (p->arp_on) {
            s->arp_note_count = 0;
            s->seq_gate_open = false;
        }
    }
}

void seq_set_hold(SynthEngine *s, bool hold) {
    s->hold_active = hold;
    if (hold) {
        if (s->held_key_idx >= 0 && s->held_base_note > 0 && s->arp_latch_count == 0) {
            s->arp_latch_notes[0] = s->held_base_note;
            s->arp_latch_count = 1;
            seq_rebuild_arp_pool(s);
        }
    } else {
        s->arp_latch_count = 0;
        if (s->held_key_idx < 0 && !s->seq_playing) {
            synth_all_notes_off(s);
            s->arp_note_count = 0;
            s->seq_gate_open = false;
        } else if (s->bank.live_patch.arp_on && s->held_key_idx >= 0) {
            seq_rebuild_arp_pool(s);
        }
    }
}

void seq_toggle_play(SynthEngine *s) {
    s->seq_playing = !s->seq_playing;
    if (s->seq_playing) {
        s->seq_cur_step = 0;
        s->clock_acc = 0x7FFFFFFFu;
        s->seq_gate_open = false;
    } else {
        s->seq_gate_open = false;
        for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
            s->voice_gate_left[i] = 0u;
        }
        if (s->held_key_idx < 0 && !s->hold_active) {
            synth_all_notes_off(s);
        }
    }
}

void seq_toggle_rec(SynthEngine *s) {
    s->seq_rec_arm = !s->seq_rec_arm;
}

void seq_tick_samples(SynthEngine *s, uint32_t num_samples) {
    const SynthPatch *p = &s->bank.live_patch;
    bool seq_running = s->seq_playing;
    bool arp_running = !seq_running && p->arp_on && (s->held_key_idx >= 0 || s->hold_active) && s->arp_note_count > 0;

    /* Per-voice gate countdown (runs even when paused so step audition previews release cleanly) */
    bool any_voice_gated = false;
    for (int vi = 0; vi < SHRUB_MAX_VOICES; vi++) {
        uint32_t rem = s->voice_gate_left[vi];
        if (rem > 0u) {
            if (rem <= num_samples) {
                s->voice_gate_left[vi] = 0u;
                synth_voice_off(s, vi);
            } else {
                s->voice_gate_left[vi] = rem - num_samples;
                any_voice_gated = true;
            }
        }
    }
    if (seq_running) {
        s->seq_gate_open = any_voice_gated;
    }

    if (!arp_running && !seq_running) return;

    uint32_t bpm = s->bank.bpm < 40 ? 40 : (s->bank.bpm > 240 ? 240 : s->bank.bpm);
    uint32_t div_shift = seq_running ? 2u : (p->arp_div & 3u);
    uint32_t step_samples = ((uint32_t)SHRUB_SAMPLE_RATE * 60u) / (bpm << div_shift);
    if (step_samples < 400u) step_samples = 400u;

    if (arp_running && s->seq_gate_open) {
        if (s->gate_samples_left <= num_samples) {
            s->seq_gate_open = false;
            synth_note_off(s, s->last_arp_note);
        } else {
            s->gate_samples_left -= num_samples;
        }
    }

    s->clock_acc += num_samples;
    if (s->clock_acc >= step_samples) {
        if (s->clock_acc > step_samples * 4u) s->clock_acc = 0;
        else s->clock_acc -= step_samples;

        uint32_t gate_len = (step_samples * (uint32_t)(p->arp_gate < 15 ? 15 : p->arp_gate)) >> 7;
        if (gate_len < 128u) gate_len = 128u;
        if (gate_len >= step_samples) gate_len = step_samples - 32u;

        if (seq_running) {
            uint8_t slen = s->bank.seq_len;
            if (slen < 1 || slen > SHRUB_SEQ_STEPS) slen = 16;
            uint8_t idx = s->seq_cur_step % slen;
            const SeqStep *st = &s->bank.seq[idx];
            if (st->active) {
                uint8_t step_len_steps = st->len;
                if (step_len_steps < 1u) step_len_steps = 1u;
                if (step_len_steps > SHRUB_SEQ_STEPS) step_len_steps = SHRUB_SEQ_STEPS;

                uint32_t frac = (step_samples * (uint32_t)(p->arp_gate < 15 ? 15 : p->arp_gate)) >> 7;
                uint32_t step_gate;
                if (p->arp_gate >= 126u) {
                    step_gate = (uint32_t)step_len_steps * step_samples;
                } else if (step_len_steps == 1u) {
                    step_gate = (frac < 128u) ? 128u : frac;
                } else {
                    step_gate = (uint32_t)(step_len_steps - 1u) * step_samples + frac;
                }

                int transpose = (s->held_key_idx >= 0 && !s->seq_rec_arm && s->held_base_note > 0)
                                ? ((int)s->held_base_note - 48) : 0;
                int sn = (int)st->note + transpose;
                if (sn < 12) sn = 12;
                if (sn > 108) sn = 108;
                uint8_t vel = st->accent ? 127 : 98;
                if (st->chord && p->chord_mode != CHORD_OFF) {
                    play_chord_now(s, p, (uint8_t)sn, vel, step_gate);
                } else {
                    int vi = synth_note_on(s, (uint8_t)sn, vel);
                    if (vi >= 0 && vi < SHRUB_MAX_VOICES) {
                        s->voice_gate_left[vi] = step_gate;
                    }
                }
                s->last_seq_note = (uint8_t)sn;
                s->seq_gate_open = true;
            }
            s->seq_cur_step = (uint8_t)((idx + 1u) % slen);
        } else if (arp_running) {
            uint8_t cnt = s->arp_note_count;
            uint8_t pos = s->arp_pos % cnt;
            uint8_t nidx = pos;
            if (p->arp_mode == ARP_DOWN) {
                nidx = (uint8_t)((cnt - 1u) - pos);
            } else if (p->arp_mode == ARP_RAND) {
                s->lfsr = (s->lfsr * 1664525u + 1013904223u);
                nidx = (uint8_t)((s->lfsr >> 16) % cnt);
            }
            uint8_t note = s->arp_notes[nidx];
            if (s->seq_gate_open) {
                synth_note_off(s, s->last_arp_note);
            }
            uint8_t vel = (pos == 0) ? 120 : 102;
            synth_note_on(s, note, vel);
            s->last_arp_note = note;
            s->last_seq_note = note;
            s->seq_gate_open = true;
            s->gate_samples_left = gate_len;

            if (p->arp_mode == ARP_UPDN && cnt > 1) {
                int next = (int)s->arp_pos + (int)s->arp_dir;
                if (next >= (int)cnt) {
                    s->arp_dir = -1;
                    next = (cnt >= 2) ? (int)cnt - 2 : 0;
                } else if (next < 0) {
                    s->arp_dir = 1;
                    next = (cnt >= 2) ? 1 : 0;
                }
                s->arp_pos = (uint8_t)next;
            } else {
                s->arp_pos = (uint8_t)((pos + 1u) % cnt);
            }
        }
    }
}
