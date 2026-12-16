// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// DB25-D DMR (dmr_db25d.c, CONFIG_DMR; docs/spec/hardware-db25d.md 4.5): what the board files share
#ifndef DB25D_DMR_H
#define DB25D_DMR_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "modem/hrc7000/hrc7000.h"

// The DMR microphone's gain (hardware-db25d.md 4.5a). The HR_C7000's microphone ADC carries only the DMR mic on this
// board (FM takes the main chip's own microphone input), so GCR_ADCL sets the DMR level alone. DB25D_MIC_GAIN_DB:
// GCR_ADCL, 0..42 dB, at init and at every DMR entry. DB25D_MIC_PCM_DB: the digital gain at mic gain step 5
// (hal_radio_t.mic_pcm_db, through the core's peak limiter); the step adds -10..+10 dB to it. Both can be set at build
// time (make DB25D_MIC_GAIN_DB=n, DB25D_MIC_PCM_DB=n)
#ifndef DB25D_MIC_GAIN_DB
#define DB25D_MIC_GAIN_DB	25u
#endif
#ifndef DB25D_MIC_PCM_DB
#define DB25D_MIC_PCM_DB	14
#endif

// DMR transmit (make DB25D_DMR_TX=1, with CONFIG_DMR; hardware-db25d.md 4.5): off until it has been checked on air
#ifndef DB25D_DMR_TX
#define DB25D_DMR_TX		0
#endif

#if CONFIG_DMR
#include "dmr_glue.h"
#include "hrc_board.h"
#include "audio_pcm.h"
#include "vocoder.h"

// Once, from the radio init, with the modem (already powered on by the radio init): the shared glue and the PCM audio
void db25d_dmr_init(hrc7000_t *modem, hrc_board_t *hb);	// fills hb's DMR and speaker hooks
#if CONFIG_AIR
extern const hal_baseband_t db25d_copy;	// the receive copy with its measured inverse (board.baseband)
#endif
// The main chip to its digital receive set and the modem into DMR; leave undoes both. The radio retunes afterwards
void db25d_dmr_enter(uint32_t rx_hz);
void db25d_dmr_leave(void);
void db25d_speaker_pcm(bool on);	// radio_db25d.c: the speaker on while the modem plays CPU samples
uint32_t db25d_dmr_phase(void);		// HR_C7000 PHASE_OUT: b29:16 / b13:0, the largest / smallest AF phase

#if DB25D_DMR_TX
#include "dmr_rfburst.h"
// DMR transmit (dmr_rfburst.h). Arm from tx() once the TX plan is set: RF_MODE's TX polarity, then hrc_rfburst_arm.
// Disarm with hrc_rfburst_disarm, the stats with hrc_rfburst_stats
void db25d_dmr_tx_arm(void);
// The per-burst RF sequences (radio_db25d.c), from the RF task (hrc_rfburst_board_t)
void db25d_burst_on(hrc_rfburst_wait_fn at, hrc_rfburst_wait_fn wait);
void db25d_burst_off(hrc_rfburst_wait_fn wait);	// wait unused: no step waits
void db25d_dmr_tx_end(void);	// radio_db25d.c: hrc_dmr_board_t.tx_end
#endif
#endif

#endif
