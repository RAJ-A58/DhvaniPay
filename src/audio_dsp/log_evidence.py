"""
DhvaniPay Stage 2 Evidence Logger (Serial -> CSV + Summary Stats)
-----------------------------------------------------------------
Captures `EVIDENCE_CSV,...` lines from the ESP32 USB Serial port
(or parses a saved Serial Monitor log file) and outputs a clean CSV
plus summary metrics (Success %, Avg Decode Latency ms, Replay Rejects)
ready to paste into your Stage 2 Evidence PDF!

Usage:
  Live ESP32 USB capture (requires `pip install pyserial`):
    python src/audio_dsp/log_evidence.py --port COM3 --label "5cm_quiet"

  Parse a saved Serial Monitor text file (zero dependencies):
    python src/audio_dsp/log_evidence.py --from-file raw_log.txt --label "75dB_noise"
"""

import argparse
import csv
import os
import sys
from datetime import datetime


HEADER = ["timestamp", "label", "seq_merchant", "amount_inr", "band", "decode_ms", "crc_ok", "status"]


def parse_evidence_line(line: str, label: str):
    line = line.strip()
    if not line.startswith("EVIDENCE_CSV,"):
        return None
    parts = line.split(",")
    if len(parts) < 7:
        return None
    return {
        "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "label": label,
        "seq_merchant": parts[1],
        "amount_inr": int(parts[2]),
        "band": parts[3],
        "decode_ms": int(parts[4]),
        "crc_ok": int(parts[5]),
        "status": parts[6],
    }


def print_summary(rows: list, out_csv: str):
    if not rows:
        print("No EVIDENCE_CSV lines captured.")
        return
    total = len(rows)
    success = sum(1 for r in rows if r["status"] == "SUCCESS")
    replay = sum(1 for r in rows if r["status"] == "REPLAY_OR_MISMATCH")
    crc_ok = sum(1 for r in rows if r["crc_ok"] == 1)
    latencies = [r["decode_ms"] for r in rows if r["status"] in ("SUCCESS", "REPLAY_OR_MISMATCH")]
    avg_ms = sum(latencies) / len(latencies) if latencies else 0.0

    print("\n=== DHVANIPAY STAGE 2 EVIDENCE SUMMARY ===")
    print(f"Saved CSV        : {out_csv}")
    print(f"Total Trials     : {total}")
    print(f"Success Rate     : {success}/{total} ({(100.0 * success / total):.1f}%)")
    print(f"CRC-8 Pass Rate  : {crc_ok}/{total} ({(100.0 * crc_ok / total):.1f}%)")
    print(f"Replay Rejected  : {replay}")
    print(f"Avg Decode Time  : {avg_ms:.1f} ms")


def save_rows(rows: list, out_csv: str):
    os.makedirs(os.path.dirname(out_csv) or ".", exist_ok=True)
    file_exists = os.path.exists(out_csv)
    with open(out_csv, "a", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=HEADER)
        if not file_exists:
            writer.writeheader()
        writer.writerows(rows)


def run_from_file(path: str, label: str, out_csv: str):
    rows = []
    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            row = parse_evidence_line(line, label)
            if row:
                rows.append(row)
    if rows:
        save_rows(rows, out_csv)
    print_summary(rows, out_csv)


def run_from_serial(port: str, baud: int, label: str, out_csv: str):
    try:
        import serial  # type: ignore
    except ImportError:
        print("Error: pyserial not installed. Run: pip install pyserial")
        sys.exit(1)

    rows = []
    print(f"Listening on {port} @ {baud} baud (label='{label}'). Press Ctrl+C to stop & summarize...")
    with serial.Serial(port, baud, timeout=1) as ser:
        try:
            while True:
                raw = ser.readline().decode("utf-8", errors="ignore")
                if raw:
                    print(raw.rstrip())
                    row = parse_evidence_line(raw, label)
                    if row:
                        rows.append(row)
                        save_rows([row], out_csv)
        except KeyboardInterrupt:
            pass
    print_summary(rows, out_csv)


def main():
    parser = argparse.ArgumentParser(description="DhvaniPay Stage 2 Evidence CSV Logger")
    parser.add_argument("--port", help="ESP32 Serial port (e.g. COM3)")
    parser.add_argument("--baud", type=int, default=115200, help="Serial baud rate (default: 115200)")
    parser.add_argument("--from-file", help="Parse saved Serial Monitor log file instead of live COM port")
    parser.add_argument("--label", default="bench_test", help="Test condition label (e.g. 5cm_quiet, 75dB_noise)")
    parser.add_argument("--out", default="docs/evidence_results.csv", help="Output CSV path")
    args = parser.parse_args()

    if args.from_file:
        run_from_file(args.from_file, args.label, args.out)
    elif args.port:
        run_from_serial(args.port, args.baud, args.label, args.out)
    else:
        parser.print_help()


if __name__ == "__main__":
    main()
