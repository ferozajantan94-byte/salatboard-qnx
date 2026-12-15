# SalatBoard for QNX 8.0

Deterministic prayer-time display engine for embedded mosque and kiosk
controllers running QNX Neutrino RTOS. Mosque displays in Indonesia and
the Gulf run 24/7 on cheap embedded boards; a missed Maghrib minute is a
visible failure. QNX gives hard real-time scheduling, so the display
refresh and countdown are RTOS-scheduled, not best-effort polling.

## Features
- Full solar prayer-time calculation on-device (no network needed):
  Fajr, Sunrise, Dhuhr, Asr, Maghrib, Isha
- Kemenag Indonesia convention (Fajr 20 deg, Isha 18 deg), Shafi'i Asr
- Any latitude/longitude/timezone via CLI args (default Jakarta)
- Next-prayer countdown for kiosk UI integration
- Pure C99 + libm, single file, cross-compiles with QNX SDP qcc

## Build
QNX target:  make            (qcc -Vgcc_ntoaarch64le)
Host test:   make host && ./salatboard-host
Makkah:      ./salatboard-host 21.4225 39.8262 3

## Category
Robotics & Medical / Embedded devices — a real-time display controller
where QNX determinism is the product requirement.
