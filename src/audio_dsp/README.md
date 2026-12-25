# `src/audio_dsp/` — Phone Acoustic Sender & Signal Tools
**Owner (Hardware Acoustic Testing):** Soumik Das (Software base already built)

## What Has Been Done
- [x] Built & upgraded [`dhvanipay_phone_sender.html`](dhvanipay_phone_sender.html) (**v2**) — zero-install offline Web Audio API sender that works in Airplane Mode (awaits `AudioContext.resume()`, `+0.15s` lead-in, and closes on `osc.onended` + output latency so trailing bits are never cut off).
- [x] Implemented 7-byte BFSK frame (`1010` preamble + `0xAA` sync + amount + `seq_payer` + `R_merchant` + `CRC-8`).
- [x] Added Tier 1 (`18.5 / 19.5 kHz`) and Tier 2 (`3.2 / 4.0 kHz`) frequency band selector.

- [x] Built [`log_evidence.py`](log_evidence.py) — Stage 2 Serial/log parser that exports `EVIDENCE_CSV` lines into `docs/evidence_results.csv` and prints Success %, CRC-8 %, Replay count, and Avg Decode ms.

## What Is To Be Done
- [ ] Run `python src/audio_dsp/log_evidence.py --port COMx --label "5cm_quiet"` during bench testing to capture real Stage 2 Evidence CSVs.
- [ ] Test audio playback volume & speaker response on Android smartphones and ₹1,000 keypad feature phones.
- [ ] Capture bit-error-rate (BER) logs at `5 cm`, `15 cm`, and `30 cm` under quiet (~40 dB) vs. mandi noise (~75 dB).

## Known Issues / Notes
- Mobile browsers require a user tap (`Play Encrypted Payment Chirp` button) before `AudioContext` is allowed to emit sound.
- Keep phone media volume at **85–100%** during 18.5/19.5 kHz transmission.
