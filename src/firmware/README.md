# `src/firmware/` — ESP32 Micro-POS Firmware
**Owners (Software):** Raj Patil (DSP & Security) & Laksh Kachure (UI, Peripherals & Sync)  
**Hardware Verification:** Nakul Yawalkar & Soumik Das

## What Has Been Done
- [x] Defined conflict-free ESP32 38-pin GPIO mapping (updated per commit `8aada90`: `GPIO 25` DAC Audio Out, `GPIO 18` Keypad `C1`).
- [x] Added & compile-verified [`mic_test/mic_test.ino`](mic_test/mic_test.ino) (**decoder v2** bench test, **0 errors**, 23% flash / 10% RAM) — `88.2 kHz` continuous ADC DMA (`esp_adc/adc_continuous.h`), 8-hop/bit quadrature correlator, DMA sample-swap handling, and Green/Red LED + bit-clarity diagnostics.
- [x] Built & compile-verified [`dhvanipay_pos/dhvanipay_pos.ino`](dhvanipay_pos/dhvanipay_pos.ino) (`arduino-cli compile --fqbn esp32:esp32:esp32` — **0 errors**, 86% flash / 17% RAM):
  - **Core 1:** `44.1 kHz` ADC1 (`GPIO 34`) sampling + energy-triggered bit alignment + 4-frequency Goertzel decoder (`18.5/19.5 kHz` & `3.2/4.0 kHz`) + `CRC-8 (0x07)` verification.
  - **Core 0:** `4×4 Keypad` amount/PIN entry, `'D'`-key `R307` fingerprint enrollment, `16×2 I2C LCD` UI, `R307` UART2 matching, `R_merchant` challenge + full NVS persistence (`batchReceipts[]` + `spentSeqRing[]`), `GPIO 25` DAC sine-wave feedback, `[EVIDENCE_CSV]` Serial logging, and Wi-Fi SHA-256 Merkle batch sync to `bank_sync_server.py`.

## What Is To Be Done (Hardware Integration)
- [ ] Flash `dhvanipay_pos.ino` onto the ESP32 38-Pin board once parts arrive.
- [ ] Calibrate Goertzel detection threshold & phone cradle alignment (`5 cm / 15 cm / 30 cm`).
- [ ] Enroll team thumbprints on R307 and test `#` Wi-Fi Merkle sync against `http://<LAPTOP_IP>:5055/api/sync`.

## Known Issues / Notes
- **ADC2 + Wi-Fi Conflict:** MAX9814/MAX4466 mic **must** stay on `GPIO 34` (`ADC1`).
- **DAC Sine Output (`GPIO 25`):** Supports both piezo buzzer and PAM8403 + mini speaker.
- **Required Arduino Libraries:** `Adafruit Fingerprint Sensor Library`, `LiquidCrystal_I2C`, `Keypad`.
