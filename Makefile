# QNX SDP 8.0 build (aarch64 target, e.g. Raspberry Pi / automotive board)
QCC = qcc
CFLAGS = -O2 -Wall
salatboard: salatboard.c
	$(QCC) -Vgcc_ntoaarch64le $(CFLAGS) -o salatboard salatboard.c -lm
host: salatboard.c
	cc $(CFLAGS) -o salatboard-host salatboard.c -lm
