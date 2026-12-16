// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// DB25-D DMR microphone gain (boards/db25d/dmr_db25d.h, docs/spec/hardware-db25d.md 4.5a): the board's digital gain
// with each mic gain step 0..10 through core/radio/mic_gain.c, and the analogue gain within GCR_ADCL's range
#include <stdio.h>
#include "dmr_db25d.h"
#include "radio/mic_gain.h"
#include "dsp/miclimit.h"

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static hal_radio_t radio = { .mic_pcm_db = DB25D_MIC_PCM_DB };
const board_t board = { .radio = &radio };

static uint16_t ambe_q8;
static int ambe_calls;

void ambeVoiceSetMicGainQ8(uint16_t q8)
{
	ambe_calls++;
	ambe_q8 = q8;
}

int main(void)
{
	CHECK(DB25D_MIC_GAIN_DB <= HRC7000_MIC_GAIN_MAX_DB);
	CHECK(!mic_gain_on_board() && mic_gain_available());
	printf("db25d mic: GCR_ADCL %u dB, PCM %d dB at step 5\n", (unsigned)DB25D_MIC_GAIN_DB, DB25D_MIC_PCM_DB);

	// Every step moves the PCM gain by 2 dB, none clamped by the limiter's table
	uint16_t prev = 0;
	for (uint8_t step = 0; step <= MIC_GAIN_STEPS; step++) {
		radio_set_mic_gain(step);
		int db = DB25D_MIC_PCM_DB + mic_gain_offset_db(step);
		CHECK(radio_mic_pcm_db() == db);
		CHECK(db >= MICLIMIT_DB_MIN && db <= MICLIMIT_DB_MAX);
		CHECK(ambe_q8 == miclimit_db_q8(db) && ambe_q8 > prev);
		printf("  step %2u: PCM %+3d dB, q8 %u\n", step, db, ambe_q8);
		prev = ambe_q8;
	}
	CHECK(ambe_calls == MIC_GAIN_STEPS + 1);
	radio_set_mic_gain(MIC_GAIN_UNITY);
	CHECK(radio_mic_pcm_db() == DB25D_MIC_PCM_DB && radio_mic_gain() == MIC_GAIN_UNITY);

	// The limiter keeps a full-scale block at the top step under its ceiling
	radio_set_mic_gain(MIC_GAIN_STEPS);
	int16_t in[160], out[160];
	for (int i = 0; i < 160; i++) {
		in[i] = (int16_t)(i & 1 ? 32767 : -32768);
	}
	miclimit_t l;
	miclimit_reset(&l, ambe_q8);
	for (int b = 0; b < 4; b++) {
		miclimit_block(&l, ambe_q8, in, out, 160);
	}
	CHECK(l.peak_out <= MICLIMIT_CEILING);

	if (failures) {
		printf("db25dMicGainTest: %d failures\n", failures);
		return 1;
	}
	printf("db25dMicGainTest: all passed\n");
	return 0;
}
