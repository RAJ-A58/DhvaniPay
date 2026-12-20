# DhvaniPay — Complete Project, Codebase & Edge-Case Reference
**Prepared For:** Laksh Kachure & Team DEADCODE (Stage 2 Prototype Submission)  
**Repository:** `https://github.com/RAJ-A58/DhvaniPay.git`  
**Stage 2 Deadline:** **5 January 2027**  
**Stage 2 Deliverables:** `6–10 slides` (or `3–5 pages`) PDF/PPT + `3–5 min` Unlisted YouTube / Google Drive video link  

---

## 1. Project Identity & Core Mission
* **Project Name:** DhvaniPay — Offline Dual-Band Acoustic & Biometric CBDC (e₹) Micro-POS
* **Team DEADCODE (VNIT Nagpur):**
  * **Raj Patil** *(Software)* — ESP32 Core 1 Goertzel DSP, `CRC-8` framing, `R_merchant` anti-replay & NVS persistence
  * **Laksh Kachure** *(Software)* — ESP32 Core 0 UI/peripherals, `bank_sync_server.py` dashboard & Stage 2 Submission PDF
  * **Nakul Yawalkar** *(Hardware)* — ₹1,929 BOM procurement, main ESP32 wiring, Replay & Power-Cut bench tests
  * **Soumik Das** *(Hardware)* — `MAX9814`/`MAX4466` mic calibration, 5–8 cm acoustic cradle, Distance/Noise CSV logs & demo video
* **The Problem Being Solved:**
  1. **25 Crore Feature Phone Exclusion:** ~250 million Indians use ₹1,000 keypad phones (JioBharat, Nokia 105) with **no camera** (cannot scan QR codes) and **no NFC** (cannot tap-to-pay).
  2. **Rural Network Blackouts:** In weekly village *mandis* and remote areas, cellular tower congestion causes **30–40%** of online UPI payments to hang or fail.
  3. **The Offline Double-Spend Paradox:** Without a live bank server, offline digital cash tokens are vulnerable to audio replay or multi-shop double-spending.
* **Our Solution:** A **₹1,929** standalone ESP32 terminal that settles offline Digital Rupee (e₹) payments in **~1.2 seconds** using sound waves (`18.5/19.5 kHz` near-ultrasound or `3.2/4.0 kHz` voice-band fallback), local `R307` fingerprint matching (or 4-digit walk-in PIN), and a 3-layer hardware + cryptographic anti-double-spend protocol.

---

## 2. End-to-End System Architecture & Data Flow

```text
[1. Customer Phone (Airplane Mode)]
    • Opens src/audio_dsp/dhvanipay_phone_sender.html (zero internet)
    • Encodes Amount + seq_payer + R_merchant + CRC-8 into 7-byte BFSK audio (1.12 s)
         │
         ▼  (5–8 cm top acoustic cradle: Tier 1 18.5/19.5 kHz OR Tier 2 3.2/4.0 kHz)
[2. DhvaniPay Micro-POS (ESP32 Dual-Core Terminal)]
    • Core 1 (audioDspTask): 44.1 kHz ADC1 (GPIO 34) -> 5 ms energy trigger -> 4-freq Goertzel DSP -> CRC-8
    • Core 0 (UI & Security): 4x4 Keypad -> R307 Thumbprint (<1s) or '#' 4-Digit PIN
                              -> Verifies R_merchant + spentSeqRing[] -> NVS Atomic Save
                              -> 16x2 I2C LCD + GPIO 25 DAC Sine Tones + Green/Red LEDs
         │
         ▼  (End-of-day '#' key over Wi-Fi hotspot -> <2 KB JSON POST)
[3. Bank / RBI e₹ Sync Server (src/sync_server/bank_sync_server.py)]
    • Recomputes SHA-256 Merkle root over receipts -> rejects tampered ledgers (400)
    • Checks (payer_id, seq_payer) globally -> catches cross-merchant double-spends
    • Credits settled ₹ balance live on http://localhost:5055
```

---

## 3. Complete Repository File Map & Deep Dive

### Root & Docs
| File | Detailed Role |
|---|---|
| [`README.md`](../README.md) | Main GitHub overview: 3-tier architecture, 3-layer anti-fraud, repo tree, BOM, and team split. |
| [`PROJECT_STATUS.md`](../PROJECT_STATUS.md) | Live sprint checklist (`[x]` done / `[ ]` pending) for all 4 members and Known Issues log (`ISS-01`–`ISS-03`). |
| [`docs/PROTOTYPE_ARCHITECTURE_AND_SPECS.md`](PROTOTYPE_ARCHITECTURE_AND_SPECS.md) | Full technical spec: 5-stage pipeline, 4 security layers, 7-byte frame layout, BOM, and CiiA-6 demo script. |
| [`docs/STAGE2_HARDWARE_AND_BUILD_GUIDE.md`](STAGE2_HARDWARE_AND_BUILD_GUIDE.md) | Shopping list, conflict-free ESP32 38-pin GPIO wiring map (`GPIO 25` DAC / `GPIO 18` Keypad), and 4 Evidence datasets. |
| [`docs/SYSTEM_DEFENSE_AND_EDGE_CASES.md`](SYSTEM_DEFENSE_AND_EDGE_CASES.md) | Viva / Q&A technical defense for evaluator questions. |
| [`docs/SciX India Hackathon.pdf`](SciX%20India%20Hackathon.pdf) | Official SciX Stage 2 rules (`6–10 slides` PDF/PPT, `3–5 min` video, **30% Evidence** weightage, deadline **5 Jan 2027**). |

### Source Code (`src/`)
| File | Detailed Implementation | Status |
|---|---|---|
| [`src/audio_dsp/dhvanipay_phone_sender.html`](../src/audio_dsp/dhvanipay_phone_sender.html) | Offline Web Audio API sender (works in Airplane Mode). Simulates customer wallet (`₹1,500` cap, `₹200/tx` limit, `seq_payer`), builds `[0xAA][AMT][SEQ_H][SEQ_L][CHAL_H][CHAL_L][CRC8]`, prepends `1010` preamble, and plays 56 bits @ `20 ms/bit` (`1.12 s`). | ✅ Ready |
| [`src/audio_dsp/log_evidence.py`](../src/audio_dsp/log_evidence.py) | Parses `EVIDENCE_CSV,...` lines from live ESP32 USB (`--port COMx`) or saved text logs (`--from-file`), appends to `docs/evidence_results.csv`, and prints Success %, CRC-8 %, Replay rejects, and Avg Decode ms. | ✅ Tested |
| [`src/firmware/dhvanipay_pos/dhvanipay_pos.ino`](../src/firmware/dhvanipay_pos/dhvanipay_pos.ino) | Dual-core ESP32 firmware: **Core 1** runs `waitForAcousticEnergy()` + 4-freq Goertzel (`goertzelMagSq`) + `computeCRC8()`; **Core 0** handles Keypad (`*`, `#`, `C`, `D` enroll), `R307` UART2 match/enroll, `16x2` LCD, `GPIO 25` DAC sine tones (`playSineToneDAC`), full `Preferences` NVS persistence, `EVIDENCE_CSV` logging, and self-contained FIPS 180-4 SHA-256 Merkle sync (`performBatchSync()`). Also supports `MOCK_SIM_MODE` for Serial testing without sensors. | ✅ Compiled (`0 errors`, 86% flash, 17% RAM) |
| [`src/sync_server/bank_sync_server.py`](../src/sync_server/bank_sync_server.py) | Zero-dependency Python 3 HTTP server (`http://localhost:5055`). Exposes `POST /api/sync`, `GET /api/state`, `POST /api/reset`. Verifies SHA-256 Merkle root (`compute_merkle_root`), tracks `spent_tokens` globally, freezes double-spending payers, and renders auto-refreshing dark-mode dashboard. | ✅ Tested |
| [`src/sync_server/test_sync_flow.py`](../src/sync_server/test_sync_flow.py) | Automated test suite: verifies (1) valid ₹200 Merkle batch settlement, (2) `400 MERKLE_MISMATCH` on tampered root, and (3) `DOUBLE_SPEND_CLAWBACK` + wallet freeze on cross-merchant token reuse. | ✅ 3/3 Passing |

---

## 4. How Every Real-World Edge Case & Drawback Is Handled

| # | Real-World Edge Case / Drawback | How DhvaniPay Handles It (Hardware + Code) |
|---|---|---|
| **1** | **₹1,000 Keypad Phone Speaker Roll-Off (`>8–12 kHz`) & No App Support** | **3-Tier Dual-Band Architecture:** Tier 1 uses `18.5/19.5 kHz` silent near-ultrasound for smartphones; Tier 2 falls back to `3.2/4.0 kHz` voice-band (passes through 100% of cheap telephony speakers via SIM Toolkit / SMS-cached tokens); Tier 3 supports phone-free / dead-battery `R307` + 4-digit PIN. |
| **2** | **Cross-Merchant Offline Double-Spend (Shop A $\to$ Shop B)** | **3-Layer RBI-Aligned Defense:** (a) Ephemeral `R_merchant` binds chirp to one merchant, (b) risk-bounded offline cap (`₹200/tx`, `₹2,000` wallet cap) limits exposure, and (c) every receipt binds `BIO_FINGER_XX` (or verified PIN) so `bank_sync_server.py` detects duplicate `(payer_id, seq_payer)` during Merkle sync and triggers `DOUBLE_SPEND_CLAWBACK` + wallet freeze. |
| **3** | **Audio Replay Attack (Recording & Replaying a Valid Chirp)** | `esp_random()` generates a fresh 16-bit `R_merchant` challenge per transaction, and `spentSeqRing[64]` (persisted in NVS) tracks spent `seq_payer` IDs. Replaying a recorded chirp fails `pktChal != rMerch || isSeqAlreadySpent(pktSeq)`, triggering Red LED + 3 error tones + LCD `"ERR: REPLAY / INVALID TOKEN!"`. |
| **4** | **Mid-Sale Power Cut & ESP32 Flash Wear-Out** | `saveStateNVS()` / `loadStateNVS()` use ESP32 wear-leveled **NVS (`Preferences`)** across 4 KB flash sectors (`>1,000,000` writes) and persist `seqMerchant`, `merchantBalance`, `batchCount`, `batchReceipts[]`, `spentRingIdx`, and `spentSeqRing[]`. Unplugging USB mid-day loses zero unsynced receipts or replay history. |
| **5** | **Loud Mandi Noise (`75+ dB`) & Bit-Boundary Drift** | `18–20 kHz` sits above market chatter (`<8 kHz`); `MAX9814` AGC normalizes gain; the 5–8 cm top acoustic cradle shields wind/crowd noise; `waitForAcousticEnergy()` waits for a 5 ms energy burst above ambient floor before locking onto the `1010` + `0xAA` preamble; `CRC-8 (0x07)` rejects any corrupted frame (`CRC_FAIL`). |
| **6** | **R307 1,000-Template Limit (Walk-In Visiting Customers)** | Regular village customers use `<1s` `R307` thumbprint matching (`'D'` key enrolls new thumbs on-device). Visiting walk-in customers press `#` during auth and enter a **4-digit offline PIN** on the 4×4 keypad—requiring zero prior enrollment. |
| **7** | **ESP32 Wi-Fi Disabling `ADC2` Pins** | `MAX9814`/`MAX4466` mic `OUT` is strictly wired to **`GPIO 34` (`ADC1_CH6`)**, which remains fully functional when Wi-Fi connects for `#` batch sync. |
| **8** | **Tampered Offline Ledger During Bank Sync** | `computeBatchMerkleRoot()` in `dhvanipay_pos.ino` hashes every receipt into a SHA-256 Merkle tree; `bank_sync_server.py` recomputes it independently and rejects mismatches with `400 MERKLE_MISMATCH`. |
| **9** | **Hearing Safety & Off-Grid Power** | Audio playback lasts `1.12 s` at conversational volume (~65 dB SPL, well below 85 dB OSHA limits). Terminal runs 48+ hours off any standard USB-C mobile power bank or 18650 cell. |

---

## 5. Exact Hardware Pinout & BOM (`₹1,929` Total)

| Module | Connections to ESP32 (38-Pin) | Unit Cost (₹) |
|---|---|---|
| **ESP32 38-Pin Dev Board** | Main dual-core 240 MHz controller | ₹499 |
| **R307 Optical Fingerprint** | `VCC -> 5V`, `GND -> GND`, `TX -> GPIO 16`, `RX -> GPIO 17` (`57,600 baud`) | ₹719 |
| **16×2 I2C LCD (`0x27`)** | `VCC -> 5V`, `GND -> GND`, `SDA -> GPIO 21`, `SCL -> GPIO 22` | ₹212 |
| **MAX9814 / MAX4466 Mic + Audio Out** | Mic `VCC -> 3V3`, `GND -> GND`, `OUT -> GPIO 34 (ADC1)`; Buzzer/Speaker `+ -> GPIO 25 (DAC1)` | ₹319 |
| **4×4 Keypad, LEDs & Cradle** | Rows `-> GPIO 13, 14, 27, 26`; Cols `-> GPIO 18, 33, 32, 4`; Green LED `-> GPIO 19`; Red LED `-> GPIO 23` (220Ω resistors) | ₹180 |
| **Total Prototype BOM** | **Complete Standalone Micro-POS** | **₹1,929** |

---

## 6. Key Changes Since Stage 1 Idea Submission
1. **Added Dual-Band Voice Fallback (`3.2/4.0 kHz`)** for ₹1,000 keypad phones whose speakers attenuate `>12 kHz`.
2. **Upgraded to 3-Layer Cross-Merchant Double-Spend Defense** (`R_merchant` + `₹200/₹2,000` cap + biometric hash Merkle clawback).
3. **Full NVS Persistence + `'D'`-Key R307 Enrollment** added to firmware so power cuts preserve unsynced batches and new users can be enrolled on-device.
4. **Updated Pinout (`GPIO 25` DAC1 / `GPIO 18` Keypad `C1`)** for clean sine-wave audio output, plus **`EVIDENCE_CSV` + `log_evidence.py`** for automated Stage 2 benchmark logging.

---

## 7. Quick Reference Commands
```powershell
# 1. Start Bank Sync Server (open http://localhost:5055 in browser)
python src/sync_server/bank_sync_server.py

# 2. Run automated Bank Sync tests (in second terminal)
python src/sync_server/test_sync_flow.py

# 3. Compile & upload ESP32 firmware
arduino-cli compile --fqbn esp32:esp32:esp32 src/firmware/dhvanipay_pos
arduino-cli upload -p COMx --fqbn esp32:esp32:esp32 src/firmware/dhvanipay_pos

# 4. Log Stage 2 Evidence CSV from ESP32 Serial
python src/audio_dsp/log_evidence.py --port COMx --label "5cm_quiet"
```
