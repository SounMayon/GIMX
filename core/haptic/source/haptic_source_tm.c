/*
 Copyright (c) 2026
 License: GPLv3
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>

#include <haptic/haptic_common.h>
#include <haptic/haptic_source.h>
#include <haptic/haptic_synth.h>

#define USB_VENDOR_ID_THRUSTMASTER       0x044F
#define USB_PRODUCT_ID_T300RS_PS4_WHEEL  0xB66D
#define USB_PRODUCT_ID_T300RS_PS3_WHEEL  0xB66E

#define TM_MAX_EFFECTS 16
#define TM_FIFO_SIZE   64

/* Opcodes Thrustmaster PC / PS3 (cf. hid-tmt300rs.c) */
#define TM_CMD_GLOBAL_OPEN_CLOSE  0x01
#define TM_CMD_GLOBAL_GAIN        0x02
#define TM_CMD_GLOBAL_SETUP       0x08
#define TM_SUBCMD_RANGE           0x11

#define TM_OP_CONDITION_UPLOAD    0x64
#define TM_OP_CONDITION_UPDATE    0x4C
#define TM_OP_CONSTANT            0x6A
#define TM_OP_PERIODIC_RAMP_UP    0x6B
#define TM_OP_PERIODIC_RAMP_MOD   0x6E
#define TM_OP_PLAY_STOP           0x89

/* Constantes Linux Input FF waveforms */
#define TM_FF_SQUARE              0x58
#define TM_FF_TRIANGLE            0x59
#define TM_FF_SINE                0x5A
#define TM_FF_SAW_UP              0x5B
#define TM_FF_SAW_DOWN            0x5C

/* Opcodes Thrustmaster PS4 natif (cf. wiki GIMX T300RS_PS4) */
#define TM_PS4_REP_LOAD_EFFECT    0x31
#define TM_PS4_REP_RUMBLE         0x34
#define TM_PS4_REP_CONDITION      0x35
#define TM_PS4_REP_ENABLE_FFB     0x38
#define TM_PS4_REP_PLAY_SLOT      0x39

typedef struct {
    uint8_t valid;
    uint8_t playing;
    uint8_t is_waveform;
    uint8_t is_ramp;
    e_haptic_core_data_type type;
    int8_t synth_slot;

    /* Paramètres Constant / Periodic / Ramp */
    int16_t level;
    int16_t offset;
    uint16_t period_ms;
    uint16_t phase;
    uint16_t duration_ms;
    uint8_t waveform;
    uint16_t slope;

    /* Paramètres Condition (Spring / Damper) */
    int16_t right_coeff;
    int16_t left_coeff;
    int16_t center;
    uint16_t deadband;
    uint16_t right_sat;
    uint16_t left_sat;
} s_tm_effect;

typedef struct {
    uint8_t is_range;
    uint8_t is_rumble;
    uint8_t tm_slot;
    uint16_t range;
} s_tm_fifo_item;

struct haptic_source_state {
    uint16_t range;
    uint8_t gain;
    uint8_t ps4_ffb_enabled;
    uint16_t ps4_rumble_strong;
    uint16_t ps4_rumble_weak;
    s_tm_effect effects[TM_MAX_EFFECTS];
    int8_t synth_owner[HAPTIC_SYNTH_SLOTS];
    s_tm_fifo_item fifo[TM_FIFO_SIZE];
    uint8_t fifo_head;
    uint8_t fifo_tail;
};

static inline uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline int16_t read_le16s(const uint8_t *p) {
    return (int16_t)read_le16(p);
}

static inline int32_t clamp_s32(int32_t val, int32_t min, int32_t max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static uint8_t s16_to_wf_u8(int32_t level) {
    level = clamp_s32(level, -32767, 32767);
    int32_t u = (level * 127) / 32767 + 128;
    return (uint8_t)clamp_s32(u, 0, 255);
}

static int8_t alloc_synth_slot(struct haptic_source_state *state, uint8_t tm_slot) {
    if (state->effects[tm_slot].synth_slot >= 0) {
        return state->effects[tm_slot].synth_slot;
    }
    for (int8_t i = 0; i < HAPTIC_SYNTH_SLOTS; ++i) {
        if (state->synth_owner[i] == -1) {
            state->synth_owner[i] = (int8_t)tm_slot;
            state->effects[tm_slot].synth_slot = i;
            return i;
        }
    }
    return -1;
}

static void free_synth_slot(struct haptic_source_state *state, uint8_t tm_slot) {
    int8_t s = state->effects[tm_slot].synth_slot;
    if (s >= 0 && s < HAPTIC_SYNTH_SLOTS) {
        state->synth_owner[s] = -1;
    }
    state->effects[tm_slot].synth_slot = -1;
}

static void fifo_push(struct haptic_source_state *state, uint8_t is_range, uint8_t is_rumble, uint8_t tm_slot, uint16_t range) {
    uint8_t next = (uint8_t)((state->fifo_head + 1) % TM_FIFO_SIZE);
    if (next == state->fifo_tail) {
        return;
    }
    state->fifo[state->fifo_head] = (s_tm_fifo_item){
        .is_range = is_range,
        .is_rumble = is_rumble,
        .tm_slot = tm_slot,
        .range = range
    };
    state->fifo_head = next;
}

static struct haptic_source_state *haptic_source_tm_init(s_haptic_core_ids ids) {
    (void)ids;
    struct haptic_source_state *state = calloc(1, sizeof(*state));
    if (!state) {
        PRINT_ERROR_ALLOC_FAILED("calloc");
        return NULL;
    }
    state->gain = 0xFF;
    state->range = 900;
    state->ps4_ffb_enabled = 1;
    for (int i = 0; i < TM_MAX_EFFECTS; ++i) {
        state->effects[i].synth_slot = -1;
    }
    for (int i = 0; i < HAPTIC_SYNTH_SLOTS; ++i) {
        state->synth_owner[i] = -1;
    }
    fifo_push(state, 1, 0, 0, 900);
    return state;
}

static void haptic_source_tm_clean(struct haptic_source_state *state) {
    free(state);
}

static uint16_t scale_saturation(uint16_t sat, e_haptic_core_data_type type) {
    uint32_t max = (type == E_DATA_TYPE_SPRING) ? 0x6AA6 : 0x7FFC;
    if (sat >= max) return 0xFFFF;
    return (uint16_t)(((uint32_t)sat * 0xFFFF) / max);
}

static void build_waveform(const s_tm_effect *eff, s_haptic_waveform *wf) {
    memset(wf, 0, sizeof(*wf));

    if (eff->is_ramp) {
        int32_t half_span = (int32_t)eff->slope;
        int32_t hi = clamp_s32((int32_t)eff->offset + half_span, -32767, 32767);
        int32_t lo = clamp_s32((int32_t)eff->offset - half_span, -32767, 32767);
        uint8_t u_hi = s16_to_wf_u8(hi);
        uint8_t u_lo = s16_to_wf_u8(lo);
        uint8_t span = (u_hi > u_lo) ? (u_hi - u_lo) : 1;
        uint32_t loops = (eff->duration_ms > 0 && eff->duration_ms != 0xFFFF) ? (eff->duration_ms / 2) : 250;
        if (loops == 0) loops = 1;

        wf->kind = E_WAVEFORM_RAMP;
        wf->l1 = u_hi;
        wf->l2 = u_lo;
        wf->direction = (eff->waveform == 0x05) ? 1 : 0;
        if (loops >= span) {
            wf->t3 = (uint8_t)clamp_s32((int32_t)(loops / span), 1, 255);
            wf->step = 1;
        } else {
            wf->t3 = 1;
            wf->step = (uint8_t)clamp_s32((int32_t)(span / loops), 1, 255);
        }
        return;
    }

    int32_t hi = clamp_s32((int32_t)eff->offset + (int32_t)eff->level, -32767, 32767);
    int32_t lo = clamp_s32((int32_t)eff->offset - (int32_t)eff->level, -32767, 32767);
    uint8_t u_hi = s16_to_wf_u8(hi);
    uint8_t u_lo = s16_to_wf_u8(lo);
    uint8_t u_mid = s16_to_wf_u8(eff->offset);
    uint8_t span = (u_hi > u_lo) ? (u_hi - u_lo) : 1;
    uint32_t total_loops = (eff->period_ms >= 2) ? (eff->period_ms / 2) : 2;

    switch (eff->waveform) {
        case TM_FF_SQUARE: {
            uint32_t half = total_loops / 2;
            if (half == 0) half = 1;
            wf->kind = E_WAVEFORM_RECTANGLE;
            wf->l1 = u_hi;
            wf->l2 = u_lo;
            wf->t1 = (uint8_t)clamp_s32((int32_t)half, 1, 255);
            wf->t2 = (uint8_t)clamp_s32((int32_t)half, 1, 255);
            wf->phase = (uint8_t)(((uint32_t)eff->phase * (wf->t1 + wf->t2)) / 65536);
            break;
        }
        case TM_FF_SAW_UP:
        case TM_FF_SAW_DOWN: {
            wf->kind = (eff->waveform == TM_FF_SAW_UP) ? E_WAVEFORM_SAWTOOTH_UP : E_WAVEFORM_SAWTOOTH_DOWN;
            wf->l0 = u_mid;
            wf->l1 = u_hi;
            wf->l2 = u_lo;
            if (total_loops >= span) {
                wf->t3 = (uint8_t)clamp_s32((int32_t)(total_loops / span), 1, 255);
                wf->step = 1;
            } else {
                wf->t3 = 1;
                wf->step = (uint8_t)clamp_s32((int32_t)(span / total_loops), 1, 255);
            }
            break;
        }
        case TM_FF_SINE:
        case TM_FF_TRIANGLE:
        default: {
            uint32_t ramp_loops = total_loops / 2;
            if (ramp_loops == 0) ramp_loops = 1;
            wf->kind = E_WAVEFORM_TRAPEZOID;
            wf->l1 = u_hi;
            wf->l2 = u_lo;
            wf->t1 = 0;
            wf->t2 = 0;
            if (ramp_loops >= span) {
                wf->t3 = (uint8_t)clamp_s32((int32_t)(ramp_loops / span), 1, 255);
                wf->step = 1;
            } else {
                wf->t3 = 1;
                wf->step = (uint8_t)clamp_s32((int32_t)(span / ramp_loops), 1, 255);
            }
            break;
        }
    }
}

/* Traitement des trames PS4 natives (0x31, 0x34, 0x35, 0x38, 0x39) */
static void process_ps4_native(struct haptic_source_state *state, size_t size, const unsigned char *data) {
    uint8_t report_id = data[0];

    switch (report_id) {
        case TM_PS4_REP_LOAD_EFFECT: {
            if (size < 12) break;
            uint8_t slot = data[1];
            uint8_t etype = data[2];
            if (slot >= TM_MAX_EFFECTS) break;
            s_tm_effect *eff = &state->effects[slot];
            eff->valid = 1;
            eff->is_waveform = 0;
            eff->is_ramp = 0;
            if (etype == 0x07) {
                eff->type = E_DATA_TYPE_SPRING;
            } else if (etype == 0x08) {
                eff->type = E_DATA_TYPE_DAMPER;
            } else if (etype == 0x04) {
                eff->type = E_DATA_TYPE_RUMBLE;
            }
            break;
        }

        case TM_PS4_REP_RUMBLE: {
            if (size < 7) break;
            /* data[1] == 0x40 (strong) ou 0x60 (weak), data[3] = intensité [0..255] */
            uint16_t level = (uint16_t)data[3] * 257U;
            if (data[1] == 0x40) {
                if (state->ps4_rumble_strong == level) break;
                state->ps4_rumble_strong = level;
            } else if (data[1] == 0x60) {
                if (state->ps4_rumble_weak == level) break;
                state->ps4_rumble_weak = level;
            }
            fifo_push(state, 0, 1, 0, 0);
            break;
        }

        case TM_PS4_REP_CONDITION: {
            if (size < 11) break;
            /* data[1] == 0x00 (Spring) ou 0x20 (Damper) */
            uint8_t is_spring = (data[1] == 0x00);
            uint8_t slot = is_spring ? 0 : 1;
			s_tm_effect *eff = &state->effects[slot];
			uint16_t r_sat = (uint16_t)data[3] * 257U;
			uint16_t l_sat = (uint16_t)data[4] * 257U;
			/* data[5..6] : intensité signée 16-bit (Spring: [-103..103], Damper: [-128..127]) */
			int16_t raw_force = read_le16s(&data[5]);
			int32_t scale = is_spring ? (32767 / 103) : (32767 / 128);
			int16_t coeff = (int16_t)clamp_s32((int32_t)raw_force * scale, -32767, 32767);
			if (eff->valid && eff->playing && eff->right_coeff == coeff && eff->right_sat == r_sat && eff->left_sat == l_sat) {
				break;
			}
			eff->valid = 1;
			eff->is_waveform = 0;
			eff->is_ramp = 0;
			eff->type = is_spring ? E_DATA_TYPE_SPRING : E_DATA_TYPE_DAMPER;
			eff->right_coeff = coeff;
			eff->left_coeff  = coeff;
			eff->center      = 0;
			eff->deadband    = 0;
			eff->right_sat   = r_sat;
			eff->left_sat    = l_sat;
			eff->playing     = state->ps4_ffb_enabled;
			fifo_push(state, 0, 0, slot, 0);
			break;
		}
		
		case TM_PS4_REP_ENABLE_FFB: {
			if (size < 4) break;
			/* 38 11 67 af = enable, 38 11 ff ff = disable/pause */
			uint8_t en = (data[2] == 0xFF && data[3] == 0xFF) ? 0 : 1;
			if (state->ps4_ffb_enabled != en) {
				state->ps4_ffb_enabled = en;
				if (!en) {
					state->ps4_rumble_strong = 0;
					state->ps4_rumble_weak = 0;
					fifo_push(state, 0, 1, 0, 0);
					for (uint8_t s = 0; s < TM_MAX_EFFECTS; ++s) {
						if (state->effects[s].valid && state->effects[s].playing) {
							state->effects[s].playing = 0;
							fifo_push(state, 0, 0, s, 0);
						}
					}
				}
			}
			break;
		}
		case TM_PS4_REP_PLAY_SLOT: {
			if (size < 4) break;
			uint8_t slot = data[1];
			if (slot >= TM_MAX_EFFECTS) break;
			s_tm_effect *eff = &state->effects[slot];
			if (eff->valid) {
				eff->playing = (data[2] != 0x00) ? 1 : 0;
				fifo_push(state, 0, 0, slot, 0);
			}
			break;
		}
	}
}

/* Traitement des trames PC / PS3 (Report ID 0x60 ou 0x05 avec opcodes hid-tmt300rs) */
static void process_pc_tmff2(struct haptic_source_state *state, size_t size, const unsigned char *data) {
	
	if (size < 32) {
		return;
	}
	const uint8_t *buf = data + 1;
	
	/* 1. Commandes globales (gain, angle de rotation) */
	if (buf[0] != 0x00) {
		if (buf[0] == TM_CMD_GLOBAL_GAIN) {
			state->gain = buf[1];
			dprintf("> TM GAIN: %u\n", state->gain);
		} else if (buf[0] == TM_CMD_GLOBAL_SETUP && buf[1] == TM_SUBCMD_RANGE) {
			uint16_t deg = read_le16(&buf[2]) / 0x3C;
			if (deg >= 40 && deg <= 1080 && deg != state->range) {
				state->range = deg;
				dprintf("> TM RANGE: %u deg\n", deg);
				fifo_push(state, 1, 0, 0, deg);
			}
		}
		return;
	}
	
	/* 2. Commandes d'effets par slot (0..15) */
	uint8_t slot = buf[1] - 1;
	if (slot >= TM_MAX_EFFECTS) {
		return;
	}
	
	uint8_t opcode = buf[2];
	s_tm_effect *eff = &state->effects[slot];
	
	switch (opcode) {
		case TM_OP_CONSTANT: {
			int32_t lvl = (int32_t)read_le16s(&buf[3]) * 2;
			int16_t new_level = (int16_t)clamp_s32(lvl, -32767, 32767);
			uint16_t new_dur = read_le16(&buf[14]);
			uint8_t is_update = (buf[13] == 0x45);
			if (is_update && eff->valid && eff->playing && eff->level == new_level && eff->duration_ms == new_dur) {
				break;
			}
			eff->valid = 1;
			eff->is_waveform = 0;
			eff->is_ramp = 0;
			eff->type = E_DATA_TYPE_CONSTANT;
			eff->level = new_level;
			eff->duration_ms = new_dur;
			if (is_update) {
				eff->playing = 1;
				alloc_synth_slot(state, slot);
				fifo_push(state, 0, 0, slot, 0);
			}
			break;
		}
		
		case TM_OP_CONDITION_UPLOAD: {
			int16_t r_db = read_le16s(&buf[7]);
			int16_t l_db = read_le16s(&buf[9]);
			e_haptic_core_data_type ctype = (buf[23] == 0x06) ? E_DATA_TYPE_SPRING : E_DATA_TYPE_DAMPER;
			eff->valid = 1;
			eff->is_waveform = 0;
			eff->is_ramp = 0;
			eff->type = ctype;
			eff->right_coeff = read_le16s(&buf[3]);
			eff->left_coeff  = read_le16s(&buf[5]);
			eff->center      = (int16_t)(((int32_t)r_db + (int32_t)l_db) / 2);
			eff->deadband    = (r_db >= l_db) ? (uint16_t)(r_db - l_db) : 0;
			eff->right_sat   = scale_saturation(read_le16(&buf[11]), ctype);
			eff->left_sat    = scale_saturation(read_le16(&buf[13]), ctype);
			eff->duration_ms = read_le16(&buf[25]);
			break;
		}
		
		case TM_OP_CONDITION_UPDATE: {
			if (!eff->valid) break;
			int16_t r_db = read_le16s(&buf[7]);
			int16_t l_db = read_le16s(&buf[9]);
			int16_t r_coeff = read_le16s(&buf[3]);
			int16_t l_coeff = read_le16s(&buf[5]);
			int16_t center  = (int16_t)(((int32_t)r_db + (int32_t)l_db) / 2);
			uint16_t db     = (r_db >= l_db) ? (uint16_t)(r_db - l_db) : 0;
			uint16_t r_sat  = scale_saturation(read_le16(&buf[11]), eff->type);
			uint16_t l_sat  = scale_saturation(read_le16(&buf[13]), eff->type);
			if (eff->playing && eff->right_coeff == r_coeff && eff->left_coeff == l_coeff &&
			eff->center == center && eff->deadband == db && eff->right_sat == r_sat && eff->left_sat == l_sat) {
				break;
			}
			eff->right_coeff = r_coeff;
			eff->left_coeff  = l_coeff;
			eff->center      = center;
			eff->deadband    = db;
			eff->right_sat   = r_sat;
			eff->left_sat    = l_sat;
			eff->duration_ms = read_le16(&buf[17]);
			if (eff->playing) {
				fifo_push(state, 0, 0, slot, 0);
			}
			break;
		}
		
		case TM_OP_PERIODIC_RAMP_UP: {
			uint8_t wf_code = buf[21];
			eff->valid       = 1;
			eff->is_waveform = 1;
			eff->type        = E_DATA_TYPE_LOGITECH_RAW;
			eff->waveform    = wf_code;
			eff->duration_ms = read_le16(&buf[23]);
			if (wf_code == 0x04 || wf_code == 0x05) {
				eff->is_ramp = 1;
				eff->slope   = read_le16(&buf[3]);
				eff->offset  = read_le16s(&buf[5]);
			} else {
				eff->is_ramp   = 0;
				eff->level     = read_le16s(&buf[3]);
				eff->offset    = read_le16s(&buf[5]);
				eff->phase     = (uint16_t)(((uint32_t)read_le16(&buf[7]) * 0x10000) / 32677);
				eff->period_ms = read_le16(&buf[9]);
				eff->waveform  = wf_code + 0x57;
			}
			break;
		}
		
		case TM_OP_PERIODIC_RAMP_MOD: {
			if (!eff->valid) break;
			if (buf[3] == 0x0F) {
				eff->is_ramp     = 0;
				eff->level       = read_le16s(&buf[4]);
				eff->offset      = read_le16s(&buf[6]);
				eff->phase       = (uint16_t)(((uint32_t)read_le16(&buf[8]) * 0x10000) / 32677);
				eff->period_ms   = read_le16(&buf[10]);
				eff->waveform    = buf[20] + 0x57;
				eff->duration_ms = read_le16(&buf[22]);
			} else if (buf[3] == 0x0B) {
				eff->is_ramp     = 1;
				eff->slope       = read_le16(&buf[4]);
				eff->offset      = read_le16s(&buf[6]);
				eff->waveform    = buf[18];
				eff->duration_ms = read_le16(&buf[20]);
			}
			if (eff->playing) {
				fifo_push(state, 0, 0, slot, 0);
			}
			break;
		}
		
		case TM_OP_PLAY_STOP: {
			if (!eff->valid) break;
			if (buf[3] == 0x41) {
				eff->playing = 1;
				if (eff->type == E_DATA_TYPE_CONSTANT || eff->is_waveform) {
					alloc_synth_slot(state, slot);
				}
			} else {
				eff->playing = 0;
			}
			fifo_push(state, 0, 0, slot, 0);
			break;
		}
	}
}

static void haptic_source_tm_process(struct haptic_source_state *state, size_t size, const unsigned char *data) {
	if (size == 0) {
		return;
	}
	if (data[0] == 0x05 || data[0] == 0x60) {
		process_pc_tmff2(state, size, data);
	} else if (data[0] == TM_PS4_REP_LOAD_EFFECT || data[0] == TM_PS4_REP_RUMBLE ||
	data[0] == TM_PS4_REP_CONDITION || data[0] == TM_PS4_REP_ENABLE_FFB ||
	data[0] == TM_PS4_REP_PLAY_SLOT) {
		process_ps4_native(state, size, data);
	}
}

static int haptic_source_tm_get(struct haptic_source_state *state, s_haptic_core_data *data) {
	if (state->fifo_head == state->fifo_tail) {
		return 0;
	}
	s_tm_fifo_item item = state->fifo[state->fifo_tail];
	state->fifo_tail = (uint8_t)((state->fifo_tail + 1) % TM_FIFO_SIZE);
	memset(data, 0, sizeof(*data));
	if (item.is_range) {
		data->type = E_DATA_TYPE_RANGE;
		data->range.value = item.range;
		return 1;
	}
	if (item.is_rumble) {
		data->type = E_DATA_TYPE_RUMBLE;
		data->playing = (state->ps4_rumble_strong > 0 || state->ps4_rumble_weak > 0) ? 1 : 0;
		data->rumble.strong = state->ps4_rumble_strong;
		data->rumble.weak   = state->ps4_rumble_weak;
		return 1;
	}
	s_tm_effect *eff = &state->effects[item.tm_slot];
	data->type = eff->type;
	data->playing = eff->playing;
	if (eff->synth_slot >= 0) {
		data->source_slot_valid = 1;
		data->source_slot = (uint8_t)eff->synth_slot;
	}
	if (eff->is_waveform) {
		data->type = E_DATA_TYPE_LOGITECH_RAW;
		data->waveform_valid = 1;
		if (eff->playing) {
			build_waveform(eff, &data->waveform);
		}
	} else if (eff->type == E_DATA_TYPE_CONSTANT) {
		data->constant.level = eff->playing ? eff->level : 0;
	} else if (eff->type == E_DATA_TYPE_SPRING) {
		data->spring.coefficient.right = eff->playing ? eff->right_coeff : 0;
		data->spring.coefficient.left  = eff->playing ? eff->left_coeff : 0;
		data->spring.center            = eff->center;
		data->spring.deadband          = eff->deadband;
		data->spring.saturation.right  = eff->right_sat;
		data->spring.saturation.left   = eff->left_sat;
	} else if (eff->type == E_DATA_TYPE_DAMPER) {
		data->damper.coefficient.right = eff->playing ? eff->right_coeff : 0;
		data->damper.coefficient.left  = eff->playing ? eff->left_coeff : 0;
		data->damper.center            = eff->center;
		data->damper.deadband          = eff->deadband;
		data->damper.saturation.right  = eff->right_sat;
		data->damper.saturation.left   = eff->left_sat;
	}
	if (!eff->playing && eff->synth_slot >= 0) {
		free_synth_slot(state, item.tm_slot);
	}
	return 1;
}

static void haptic_source_tm_ended(struct haptic_source_state *state, unsigned int synth_slot) {
	if (synth_slot < HAPTIC_SYNTH_SLOTS) {
		int8_t tm_slot = state->synth_owner[synth_slot];
		if (tm_slot >= 0 && tm_slot < TM_MAX_EFFECTS) {
			state->effects[tm_slot].playing = 0;
			state->effects[tm_slot].synth_slot = -1;
		}
		state->synth_owner[synth_slot] = -1;
	}
}

static s_haptic_core_ids haptic_source_tm_ids[] = {
	{ .vid = USB_VENDOR_ID_THRUSTMASTER, .pid = USB_PRODUCT_ID_T300RS_PS4_WHEEL },
	{ .vid = USB_VENDOR_ID_THRUSTMASTER, .pid = USB_PRODUCT_ID_T300RS_PS3_WHEEL },
	{ .vid = 0x0000, .pid = 0x0000 }
};

static s_haptic_source source_tm = {
	.name    = "haptic_source_tm",
	.ids     = haptic_source_tm_ids,
	.init    = haptic_source_tm_init,
	.clean   = haptic_source_tm_clean,
	.process = haptic_source_tm_process,
	.get     = haptic_source_tm_get,
	.ended   = haptic_source_tm_ended
};

void haptic_source_tm_constructor(void) attribute((constructor));

void haptic_source_tm_constructor(void) {
	if (haptic_source_register(&source_tm) == -1) {
		PRINT_ERROR_OTHER("failed to register source");
	}
}