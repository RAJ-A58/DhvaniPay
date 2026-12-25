# DhvaniPay — Live Project Status, Tasks & Issues Tracker
**Hackathon:** SciX India Hackathon — Stage 2 Prototype (6 Dec 2026 – 5 Jan 2027)  
**Team:** DEADCODE (VNIT Nagpur)

---

## 1. Equal 4-Member Work Split (Software: Raj & Laksh | Hardware: Nakul & Soumik)

| Member | Track | Primary Ownership | Repo Folder |
|---|---|---|---|
| **Raj Patil** | **Software** | ESP32 Core 1 Goertzel DSP (`18.5/19.5 kHz` + `3.2/4.0 kHz`), `CRC-8` parser, `R_merchant` anti-replay & NVS atomic ping-pong ledger | `src/firmware/` |
| **Laksh Kachure** | **Software** | ESP32 Core 0 UI/peripherals (LCD, Keypad, R307 UART, Buzzer/LEDs, Wi-Fi Merkle upload), `bank_sync_server.py` dashboard & Stage 2 Evidence PDF | `src/firmware/`, `src/sync_server/`, `docs/` |
| **Nakul Yawalkar** | **Hardware** | ₹1,929 BOM procurement, main ESP32 wiring (R307, LCD, Keypad, Buzzer/LEDs), Replay Attack (10/10) & Power-Cut (5/5) hardware tests | `docs/`, Bench Hardware |
| **Soumik Das** | **Hardware** | MAX9814 mic calibration, 5–8 cm acoustic cradle enclosure, Airplane-Mode phone tests, Distance & 75 dB Noise CSV benchmarks & demo video | `src/audio_dsp/`, Enclosure |

---

## 2. What Has Been Done (Completed)
- [x] **Stage 1 Approved:** Shortlisted for Stage 2 Prototype Phase (deadline: 5 Jan 2027).
- [x] **Architecture Finalized (Fail-Proof v2):** Dual-band acoustic protocol, 3-layer double-spend defense, torn-write-proof NVS ledger, and hybrid R307/PIN auth.
- [x] **Repository Cleaned:** Focused 100% on DhvaniPay prototype (`docs/` and `src/`).
- [x] **Hardware Wiring Guide:** Conflict-free ESP32 38-pin GPIO map written (`docs/STAGE2_HARDWARE_AND_BUILD_GUIDE.md`).
- [x] **Module A Upgraded (v2):** Offline Airplane-Mode BFSK + CRC-8 phone sender (`src/audio_dsp/dhvanipay_phone_sender.html`, fixed `osc.onended` & `ctx.resume()` tail-bit cutoff) + Stage 2 Evidence CSV logger (`src/audio_dsp/log_evidence.py`).
- [x] **Hardware Bench Decoder Added (`mic_test.ino` v2):** `88.2 kHz` ADC continuous DMA + 8-hop/bit quadrature decoder (`src/firmware/mic_test/mic_test.ino`, compiled 0 errors, 23% flash).
- [x] **Module E Built & Verified:** Local Bank Merkle Batch Sync server & fraud monitor (`src/sync_server/bank_sync_server.py`, all 3 automated tests passing).
- [x] **ESP32 Pinout Updated (`8aada90`):** Laksh updated `GPIO 25` (DAC sine-wave output) & `GPIO 18` (Keypad `C1`).
- [x] **Module B/C/D Firmware Written & Compile-Verified:** Dual-core ESP32 receiver firmware (`src/firmware/dhvanipay_pos/dhvanipay_pos.ino`) with full NVS receipt/replay persistence, `'D'`-key R307 enrollment, energy-triggered Goertzel alignment, and `[EVIDENCE_CSV]` Serial logging — compiled with 0 errors (`esp32:esp32:esp32`, 86% flash, 17% RAM).

---

## 3. What Is To Be Done (Balanced Sprint Checklist)

### Software Track — Raj & Laksh
- [x] **Raj:** Implement ESP32 Core 1 `44.1 kHz` ADC1 (`GPIO 34`) sampling + 4-frequency Goertzel decoder + `CRC-8` verification (`src/firmware/dhvanipay_pos.ino`).
- [x] **Raj:** Implement `R_merchant` challenge lock + spent-sequence ring buffer + NVS monotonic counter (`src/firmware/dhvanipay_pos.ino`).
- [x] **Laksh:** Implement ESP32 Core 0 peripheral drivers (16×2 I2C LCD menus, 4×4 Keypad amount/PIN, R307 `<1s` UART match, `GPIO 25` DAC/LEDs) + `#` Wi-Fi SHA-256 Merkle sync (`src/firmware/dhvanipay_pos.ino`).
- [x] **Laksh (with Raj):** Build `src/sync_server/bank_sync_server.py` (Merkle proof verifier + live merchant balance & double-spend alert web UI — tested via `test_sync_flow.py`).
- [ ] **Laksh (+ Raj):** Compile final 6–10 slide Stage 2 Evidence PDF & 3–5 min video using [`docs/STAGE2_PROJECT_REFERENCE.md`](docs/STAGE2_PROJECT_REFERENCE.md), hardware photos, and `docs/evidence_results.csv`.

### Hardware Track — Nakul & Soumik
- [ ] **Nakul:** Procure ₹1,929 BOM components and verify headers/cables (ESP32, R307, I2C LCD, MAX9814, Keypad, LEDs, Buzzer).
- [ ] **Nakul:** Wire R307 (`GPIO 16/17`), 16×2 I2C LCD (`GPIO 21/22`), 4×4 Keypad, Buzzer & Red/Green LEDs on breadboard.
- [ ] **Soumik:** Wire & calibrate MAX9814 AGC mic (`GPIO 34`, 3.3V) and build the **5–8 cm top acoustic alignment cradle enclosure**.
- [ ] **Soumik:** Test `dhvanipay_phone_sender.html` in Airplane Mode across smartphone (`18.5/19.5 kHz`) and keypad phone (`3.2/4.0 kHz`) speakers.
- [ ] **Nakul:** Run & document **Replay Attack Test** (10 recorded playbacks -> 10/10 rejected) & **Power-Cut Test** (5 mid-tx USB pulls -> NVS intact).
- [ ] **Soumik:** Run & log **Distance Test** (`5 / 15 / 30 cm`) & **75 dB Mandi Noise Test** (CSV logs) + record the **3–5 min live hardware demo video**.

---

## 4. Known Issues & Blockers Log

| ID | Component | Issue / Observation | Owner | Status |
|---|---|---|---|---|
| `ISS-01` | Hardware Procurement | Awaiting delivery of ESP32, R307, MAX9814, LCD, and Keypad. | Nakul / Soumik | **Open** |
| `ISS-02` | Feature Phone Audio | Basic RTOS phones roll off above 8–12 kHz; requires testing Tier 2 (`3.2/4.0 kHz`) on actual keypad hardware. | Soumik | **To Test** |
| `ISS-03` | ESP32 ADC2 Conflict | Wi-Fi disables ADC2; MAX9814 mic **must** remain on `GPIO 34` (ADC1). | Raj / Nakul | **Mitigated in Pinout** |
