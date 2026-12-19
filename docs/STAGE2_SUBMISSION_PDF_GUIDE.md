# DhvaniPay — Stage 2 Prototype PDF & Video Submission Guide
**Owner:** Laksh Kachure (with test data & photos from Nakul & Soumik)  
**Submission Deadline:** **5 January 2027** (SciX App)  
**Deliverables:**
1. **1 Document:** `6–10 slides` (or `3–5 pages`) exported as **PDF** (or PPT)
2. **1 Video Link:** `3–5 minutes` on **YouTube (Unlisted)** or **Google Drive ("Anyone with the link can view")**

---

## 1. Official Stage 2 Rubric & Format Rules
* **Document Length:** Strictly **6–10 slides** (recommend **8 slides**).
* **Highest Weightage:** **Evidence = 30%** (*"Show what worked, and be honest about what didn't"*).
* **Video Rules:**
  * Must be **3–5 minutes** (do **not** go over 5 minutes!).
  * At least **one team member must appear or speak** on camera.
  * Show the **real wired hardware** up close and running live—no slide-only/animation-only videos!
  * **Mandatory Check:** Open the final video link in an **Incognito browser window** before submitting on SciX.

---

## 2. Slide-by-Slide Blueprint (8 Slides)

### Slide 1: Title & Prototype Snapshot
* **Project:** DhvaniPay — Offline Dual-Band Acoustic & Biometric CBDC (e₹) Micro-POS
* **Team:** DEADCODE (Raj Patil, Nakul Yawalkar, Soumik Das, Laksh Kachure — VNIT Nagpur)
* **Visual:** Hero photo of the assembled physical hardware box + phone in the acoustic cradle.

### Slide 2: What We Built & Changes Since Stage 1
* **Built Hardware & Software:**
  * ESP32 Dual-Core Terminal (`src/firmware/dhvanipay_pos/dhvanipay_pos.ino`)
  * Offline Airplane-Mode Phone Sender (`src/audio_dsp/dhvanipay_phone_sender.html`)
  * Bank Merkle Sync & Fraud Monitor (`src/sync_server/bank_sync_server.py`)
* **Key Engineering Upgrades Since Stage 1 (Why We Changed Them):**
  1. **Added Dual-Band Fallback (`3.2/4.0 kHz`):** Basic ₹1,000 keypad phone speakers attenuate `>12 kHz`, so we added voice-band fallback alongside `18.5/19.5 kHz` near-ultrasound.
  2. **3-Layer Cross-Merchant Defense:** Added `₹200/tx` offline cap + `R307` biometric hash binding + Merkle clawback (fixing the limitation of a merchant-only counter).
  3. **Full NVS Persistence & `GPIO 25` DAC:** Persisted unsynced `batchReceipts[]` and `spentSeqRing[]` in ESP32 NVS, and mapped `GPIO 25` (DAC1) for clean sine-wave audio feedback.

### Slide 3: How It Works (Principle & System Pipeline)
* **4-Step Flow Diagram:** `4×4 Keypad (₹ Amt)` $\to$ `R307 Thumb / 4-Digit PIN` $\to$ `Phone 1.12s BFSK Chirp` $\to$ `ESP32 Goertzel + NVS Lock + LCD`
* **7-Byte Acoustic Frame:** `[0xAA Sync] [Amount] [Seq_H/L] [R_merchant_H/L] [CRC-8]` (`20 ms/bit`).
* **Software & Tools Used:** Arduino ESP32 Core `4.0.0`, Goertzel DSP (`44.1 kHz` ADC1 `GPIO 34`), `Adafruit_Fingerprint`, `LiquidCrystal_I2C`, `Keypad`, Web Audio API, Python 3 HTTP/SHA-256 Merkle server.

### Slide 4: Hardware Wiring & Real Prototype Photos
* **Include:**
  * Clear close-up photo of the breadboard / enclosure wiring (`R307`, `MAX9814/MAX4466`, `16×2 LCD`, `4×4 Keypad`, `Red/Green LEDs`, `GPIO 25` buzzer/speaker).
  * Conflict-free pinout table from [`STAGE2_HARDWARE_AND_BUILD_GUIDE.md`](STAGE2_HARDWARE_AND_BUILD_GUIDE.md).

### Slide 5: Proof That It Works — Acoustic & Distance Benchmarks *(Evidence — 30%)*
* **Source Data:** Run `python src/audio_dsp/log_evidence.py` during bench tests and paste the real numbers from `docs/evidence_results.csv`:

| Test Condition | Band | Trials | Success Rate (%) | CRC-8 Pass (%) | Avg Decode (ms) |
|---|---|---|---|---|---|
| `5 cm` Acoustic Cradle (Quiet ~40 dB) | `18.5/19.5 kHz` | 20 | *(fill)* | *(fill)* | *(fill)* |
| `15 cm` Open Air (Quiet) | `18.5/19.5 kHz` | 20 | *(fill)* | *(fill)* | *(fill)* |
| `30 cm` Open Air (Quiet) | `18.5/19.5 kHz` | 20 | *(fill)* | *(fill)* | *(fill)* |
| `5 cm` Cradle (**75 dB Mandi Noise**) | `18.5/19.5 kHz` | 20 | *(fill)* | *(fill)* | *(fill)* |
| `5 cm` Cradle (**Keypad Phone**) | `3.2/4.0 kHz` | 20 | *(fill)* | *(fill)* | *(fill)* |

### Slide 6: Proof That It Works — Security, Power-Cut & Bank Sync *(Evidence — 30%)*
* **Replay Attack Rejection Test:** `10/10` recorded playback attempts rejected (`ERR: REPLAY / INVALID TOKEN!`) + photo of Red LED / LCD error.
* **Power-Cut Torn-Write Test:** `5/5` mid-session USB disconnects verified — NVS retained exact `merchantBalance`, `seqMerchant`, and unsynced `batchReceipts[]`.
* **Bank Merkle Sync Screenshot:** Screenshot of `http://localhost:5055` showing **Verified ₹ Settlement** AND **Cross-Merchant Double-Spend Clawback Alert** (from `test_sync_flow.py` / live ESP32 `#` sync).

### Slide 7: Actual Cost & Path to Scale
* **Prototype Actual Spend:** Itemized ₹1,929 table (ESP32 ₹499, R307 ₹719, LCD ₹212, Mic/Speaker ₹319, Keypad/Cradle ₹180).
* **Scale Economics (10,000+ Units):** Custom ESP32-S3/C3 PCB + bulk R307/optical module drops BOM under **₹800/unit**, priced at ~₹1,500 one-time with **₹0/month SIM rental** (vs. ₹125/month Cloud Soundboxes).

### Slide 8: Honest Challenges, Limitations & Next Steps
* **Be Honest (Judges Reward This):**
  * Basic ₹1,000 RTOS keypad phones require Tier 2 (`3.2/4.0 kHz`) audible chirps because of 8 kHz speaker roll-off.
  * `18.5/19.5 kHz` range drops beyond ~30 cm without the 5–8 cm acoustic cradle.
  * Currently uses a local Python bank simulator (`bank_sync_server.py`) instead of live NPCI/RBI e₹ sandbox APIs.
* **Next Steps (For CiiA-6 Mumbai):** Custom 3D-printed enclosure, PCB fabrication, and RBI e₹ sandbox integration.

---

## 3. 3–5 Minute Demo Video Shot List
1. **0:00 – 0:45 | Intro & Hardware Walkthrough:** Team member on camera introducing DhvaniPay and pointing to each wired part up close.
2. **0:45 – 2:15 | Live Airplane Mode Payment:** Show phone in Airplane Mode $\to$ enter `₹50` on keypad $\to$ scan thumb on R307 $\to$ play chirp in cradle $\to$ LCD flashes `Rs.50 RECEIVED! OFFLINE OK`.
3. **2:15 – 3:00 | Live Replay Attack Failure:** Play recorded chirp from a second phone $\to$ show Red LED + 3 buzzes + `ERR: REPLAY / INVALID TOKEN!`.
4. **3:00 – 4:00 | Live Bank Merkle Sync:** Turn on hotspot $\to$ press `#` $\to$ show laptop dashboard at `http://localhost:5055` updating live with Merkle root verified.
5. **4:00 – 4:30 | Results & Wrap-Up:** Briefly show your Distance/Noise test results and what's next for CiiA-6.
