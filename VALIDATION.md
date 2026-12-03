# Validation for 0.1.1

- Tested native Kuma states `up`, `down`, `pending`, and `maintenance` in the C++ model, with the original binary states retained.

## Previous simulator test (0.1.0)

- C++ model tests: connectivity input, warning/critical classification, stale heartbeat, NUT status codes, unit conversion and severity ordering.
- Official Tessera catalog checker: passed.
- Built with the ESPHome host renderer using Tessera tag `screens-v0.4.109` (firmware 0.68.0). Visually checked the compact 2×2 Paperless warning on the Guition profile.
- No physical ESP32 build or flash, no live Home Assistant entity mapping, and no completed three-size preview matrix. Start with one test display.
