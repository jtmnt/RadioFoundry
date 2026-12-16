# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# This board's host tests, included by tests/host/Makefile and run from there. HERE is this directory, read while the
# file is included; recipes use $< (the test, first) and $^ instead, which keep the paths they were given
HERE := $(dir $(lastword $(MAKEFILE_LIST)))

# The factory calibration page (hardware-db25d.md 6)
TESTS   += db25dCalTest
db25dCalTest: $(HERE)db25dCalTest.c $(HERE)../calibration_db25d.c $(CORE)/radio/sql_rssi.c $(HERE)../db25d.h $(CORE)/radio/cal_curve.h \
		$(ROOT)/platform/hrc7000/dmr_rfburst_timing.h
	$(CC) $(CFLAGS) -I$(ROOT)/hal -I$(ROOT)/platform/hrc7000 -I$(dir $<).. -Wshadow -o $@ $(filter %.c,$^)

# The BL2 in front of the application (boot/db25d): the stub load, dropped frames, the window, a cold UART.
# The test includes boot.c, which includes the shared protocol (boot/hrc7000/stage.c)
TESTS   += bootDb25dTest
bootDb25dTest: $(HERE)bootDb25dTest.c $(ROOT)/boot/db25d/boot.c $(ROOT)/boot/hrc7000/stage.c
	$(CC) $(CFLAGS) -Wshadow -o $@ $<

# The DMR microphone gain with each mic gain step (dmr_db25d.h, core/radio/mic_gain.c)
TESTS   += db25dMicGainTest
db25dMicGainTest: $(HERE)db25dMicGainTest.c $(CORE)/radio/mic_gain.c $(HERE)../dmr_db25d.h $(CORE)/radio/mic_gain.h \
		$(CORE)/dsp/miclimit.h $(ROOT)/hal/hal_radio.h
	$(CC) $(CFLAGS) -I$(ROOT)/hal -I$(ROOT)/platform/hrc7000 -I$(dir $<).. -Wshadow -DCONFIG_IMBE=0 -o $@ $(filter %.c,$^)

run-boards:: db25dCalTest bootDb25dTest db25dMicGainTest
	./db25dCalTest
	./bootDb25dTest
	./db25dMicGainTest
