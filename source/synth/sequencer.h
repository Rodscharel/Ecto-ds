#ifndef SHRUB_SEQUENCER_H
#define SHRUB_SEQUENCER_H

#include "dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

uint8_t seq_quantize_note(uint8_t note, uint8_t scale_type, uint8_t scale_root);
void seq_rebuild_arp_pool(SynthEngine *s);
void seq_trigger_key_down(SynthEngine *s, int8_t key_idx, uint8_t midi_note);
void seq_trigger_key_up(SynthEngine *s);
void seq_set_hold(SynthEngine *s, bool hold);
void seq_toggle_play(SynthEngine *s);
void seq_toggle_rec(SynthEngine *s);
void seq_tick_samples(SynthEngine *s, uint32_t num_samples);

#ifdef __cplusplus
}
#endif

#endif /* SHRUB_SEQUENCER_H */
