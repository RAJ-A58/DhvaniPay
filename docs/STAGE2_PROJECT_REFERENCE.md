# DhvaniPay — Complete Project & Repository Reference
**For:** Laksh Kachure & Team DEADCODE (Stage 2 PDF & Video Preparation)  
**Repository:** `https://github.com/RAJ-A58/DhvaniPay.git`  
**Stage 2 Deadline:** **5 January 2027**  
**Stage 2 Deliverables:** `6–10 slides` (or `3–5 pages`) PDF/PPT + `3–5 min` Unlisted YouTube / Google Drive video link  

---

## 1. Project Summary
* **Name:** DhvaniPay — Offline Dual-Band Acoustic & Biometric CBDC (e₹) Micro-POS
* **Team:** DEADCODE (Raj Patil, Nakul Yawalkar, Soumik Das, Laksh Kachure — VNIT Nagpur)
* **Problem:** Over 25 crore Indians use ₹1,000 keypad feature phones lacking cameras (no QR) and NFC (no tap-to-pay), while cellular congestion in rural weekly *mandis* causes 30–40% of online UPI transactions to fail.
* **Solution:** A ₹1,929 standalone ESP32 terminal that settles offline Digital Rupee (e₹) payments in ~1.2 seconds using sound waves (`18.5/19.5 kHz` near-ultrasound for smartphones, `3.2/4.0 kHz` voice-band fallback for keypad phones), local `R307` fingerprint verification (or 4-digit walk-in PIN), and a 3-layer anti-double-spend protocol (`R_merchant` challenge, `₹200/tx` & `₹2,000` offline cap, and biometric-bound Merkle batch sync).

---

## 2. Complete Repository File Map (What Every File Does)

### Root Files
| File | Purpose |
|---|---|
| [`README.md`](../README.md) | Project overview, 3-tier architecture summary, ₹1,929 BOM, and team work split. |
| [`PROJECT_STATUS.md`](../PROJECT_STATUS.md) | Live 4-member task checklist (`[x]` done / `[ ]` pending) and Known Issues log (`ISS-01` to `ISS-03`). |

### Documentation (`docs/`)
| File | Purpose |
|---|---|
| [`docs/PROTOTYPE_ARCHITECTURE_AND_SPECS.md`](PROTOTYPE_ARCHITECTURE_AND_SPECS.md) | End-to-end 5-stage pipeline, 4 security layers, 7-byte BFSK frame layout, BOM, and live demo script. |
| [`docs/STAGE2_HARDWARE_AND_BUILD_GUIDE.md`](STAGE2_HARDWARE_AND_BUILD_GUIDE.md) | Component shopping list, conflict-free ESP32 38-pin GPIO wiring map, and 4 Evidence datasets. |
| [`docs/SYSTEM_DEFENSE_AND_EDGE_CASES.md`](SYSTEM_DEFENSE_AND_EDGE_CASES.md) | Technical Q&A covering keypad speaker limits, cross-merchant double-spend, mandi noise, flash wear, and battery life. |
| [`docs/SciX India Hackathon.pdf`](SciX%20India%20Hackathon.pdf) | Official SciX India Hackathon handbook and Stage 2 rubric (`Evidence = 30%`). |
| [`docs/README.md`](README.md) | Documentation folder index. |

### Source Code (`src/`)
| File | Purpose | Status |
|---|---|---|
| [`src/audio_dsp/dhvanipay_phone_sender.html`](../src/audio_dsp/dhvanipay_phone_sender.html) | Zero-install offline web app for smartphones in Airplane Mode. Generates the 7-byte BFSK + `CRC-8` audio chirp in Tier 1 (`18.5/19.5 kHz`) or Tier 2 (`3.2/4.0 kHz`). | ✅ Ready |
| [`src/audio_dsp/log_evidence.py`](../src/audio_dsp/log_evidence.py) | Captures `EVIDENCE_CSV,...` lines from ESP32 Serial (`--port COMx`) or saved log files (`--from-file`), exports `docs/evidence_results.csv`, and prints Success %, CRC-8 %, Replay rejects, and Avg Decode ms. | ✅ Tested |
| [`src/firmware/dhvanipay_pos/dhvanipay_pos.ino`](../src/firmware/dhvanipay_pos/dhvanipay_pos.ino) | Dual-core ESP32 Arduino firmware: Core 1 `44.1 kHz` Goertzel DSP + energy trigger; Core 0 keypad/LCD/R307/DAC/NVS persistence + Wi-Fi SHA-256 Merkle upload. | ✅ Compiled (0 errors, 86% flash, 17% RAM) |
| [`src/sync_server/bank_sync_server.py`](../src/sync_server/bank_sync_server.py) | Local Python 3 HTTP bank server + live dashboard (`http://localhost:5055`). Verifies SHA-256 Merkle roots and flags cross-merchant double-spends (`DOUBLE_SPEND_CLAWBACK`). | ✅ Tested |
| [`src/sync_server/test_sync_flow.py`](../src/sync_server/test_sync_flow.py) | Automated test script verifying valid ₹200 batch settlement, tampered Merkle rejection (`400`), and cross-merchant double-spend freeze. | ✅ 3/3 Passing |

---

## 3. Exact Technical Specifications & Numbers
* **Audio Frame (`7 bytes = 56 bits @ 20 ms/bit = 1.12 s`):** `1010` preamble + `0xAA` sync + `Amount (1B)` + `seq_payer (2B)` + `R_merchant (2B)` + `CRC-8 poly 0x07 (1B)`.
* **Frequency Bands:** Tier 1 = `18.5 kHz` (`0`) / `19.5 kHz` (`1`); Tier 2 = `3.2 kHz` (`0`) / `4.0 kHz` (`1`).
* **ESP32 Pinout:** Mic `OUT -> GPIO 34 (ADC1)`, R307 `UART2 -> GPIO 16/17 (57,600 baud)`, LCD `I2C -> GPIO 21/22`, Keypad Rows `-> GPIO 13, 14, 27, 26`, Keypad Cols `-> GPIO 18, 33, 32, 4`, DAC Audio/Buzzer `-> GPIO 25 (DAC1)`, Green LED `-> GPIO 19`, Red LED `-> GPIO 23`.
* **Offline Risk Limits:** `₹200` max per transaction, `₹2,000` cumulative offline cap.
* **Key Controls on 4×4 Keypad:** `0–9` amount/PIN, `*` confirm, `#` Wi-Fi Merkle sync (when idle) or walk-in PIN mode (during auth), `C` cancel/clear, `D` enroll new R307 fingerprint.
* **Hardware BOM (`₹1,929`):** ESP32 (`₹499`) + R307 (`₹719`) + 16×2 I2C LCD (`₹212`) + MAX9814/MAX4466 Mic & Speaker/Buzzer (`₹319`) + 4×4 Keypad, LEDs, Wires & Cradle (`₹180`).

---

## 4. Key Changes Made Since Stage 1 Idea Submission
1. **Dual-Band Acoustic Fallback (`3.2/4.0 kHz`):** Added voice-band support for ₹1,000 RTOS keypad phones whose speakers attenuate `>12 kHz`.
2. **3-Layer Cross-Merchant Double-Spend Defense:** Combined `R_merchant` replay lock, `₹200/₹2,000` offline caps, and R307 biometric hash binding with Merkle clawback.
3. **Full NVS Persistence:** `dhvanipay_pos.ino` persists `batchReceipts[]`, `batchCount`, and `spentSeqRing[]` (not just balance) so power cuts lose zero data.
4. **Updated Pinout (`GPIO 25` DAC1 / `GPIO 18` Keypad C1):** Moved audio output to `GPIO 25` for clean sine-wave tones.

---

## 5. Commands to Run & Test Everything
```powershell
# 1. Start Bank Sync Server (open http://localhost:5055 in browser)
python src/sync_server/bank_sync_server.py

# 2. Run automated Bank Sync verification (in second terminal)
python src/sync_server/test_sync_flow.py

# 3. Compile ESP32 firmware
arduino-cli compile --fqbn esp32:esp32:esp32 src/firmware/dhvanipay_pos

# 4. Upload to ESP32 (replace COMx with port from `arduino-cli board list`)
arduino-cli upload -p COMx --fqbn esp32:esp32:esp32 src/firmware/dhvanipay_pos

# 5. Capture Stage 2 Evidence CSV from ESP32 Serial
python src/audio_dsp/log_evidence.py --port COMx --label "5cm_quiet"
```
