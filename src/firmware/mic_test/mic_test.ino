/*
 * DhvaniPay microphone test (decoder v2). Uses the same listening code as the full firmware.
 *
 * Wiring (USB unplugged):  mic Vdd -> 3V3   mic GND -> GND   mic Out -> G34
 *                          leave Gain and AR empty
 * LEDs: green = payment sound understood, red = sound heard but damaged
 * Serial Monitor: 115200 baud
 */
#include <Arduino.h>
#include <math.h>
#include "esp_adc/adc_continuous.h"
#include "esp_timer.h"

#define LED_GREEN_PIN   19
#define LED_RED_PIN     23
#define ADC_REQUEST_HZ  88200
#define BIT_DURATION_MS 20
#define F_T1_0 18500.0f   // silent band
#define F_T1_1 19500.0f
#define F_T2_0  3200.0f   // audible band
#define F_T2_1  4000.0f

uint8_t computeCRC8(const uint8_t* data, size_t len) {
  uint8_t crc = 0x00;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? ((crc << 1) ^ 0x07) : (crc << 1);
    }
  }
  return crc;
}

// DSP-CORE-BEGIN
#define HOPS_PER_BIT   8       // check the bit timing every 2.5 ms
#define FRAME_BITS     60      // 4 preamble bits + 56 packet bits
#define HISTORY_HOPS   (FRAME_BITS * HOPS_PER_BIT)
#define MIN_CONTRAST   0.50f   // average tone clarity needed, 0 = noise, 1 = perfect
#define SYNC_MIN       0.40f   // each of the 12 sync bits must be at least this clear
#define SETTLE_HOPS    (2 * HOPS_PER_BIT)  // after a first match, keep looking 2 bits for a better one

enum DecodeResult { DEC_NONE, DEC_OK, DEC_CRC_FAIL };

struct FrameCandidate {
  uint8_t packet[7];
  float   bits[FRAME_BITS];  // per-bit clarity, +ve means 1
  float   contrast;          // average clarity over the frame
  bool    crcOk, isTier1, swapped;
};

struct AcousticDecoder {
  // Tone order: Tier 1 "0", Tier 1 "1", Tier 2 "0", Tier 2 "1"
  float oscCos[4], oscSin[4], stepCos[4], stepSin[4];
  // ESP32 DMA can deliver each pair of samples in swapped order. Order 0 is as
  // received, order 1 is swapped. Both are decoded and the clearest reading wins.
  float sumRe[2][4], sumIm[2][4];
  float hopRe[2][4][HOPS_PER_BIT], hopIm[2][4][HOPS_PER_BIT];
  float history[2][2][HISTORY_HOPS];   // [order][tier][hop], +ve means bit 1
  float meter[4];                      // peak tone amplitude in ADC counts
  float dc, samplesPerHop, nextHop;
  uint32_t sampleInHop, hopCount;
  int   settle;                        // hops left before choosing the best candidate, 0 = none
  FrameCandidate best;                 // clearest frame found so far
  uint8_t packet[7];                   // result when DEC_OK
  bool  isTier1, swapped;
  float contrast;

  void reset(float sampleRate) {
    const float f[4] = {F_T1_0, F_T1_1, F_T2_0, F_T2_1};
    memset(this, 0, sizeof(*this));
    for (int t = 0; t < 4; t++) {
      float w = 2.0f * 3.14159265f * f[t] / sampleRate;
      oscCos[t] = 1.0f;
      stepCos[t] = cosf(w);
      stepSin[t] = sinf(w);
    }
    samplesPerHop = sampleRate * (BIT_DURATION_MS / 1000.0f) / HOPS_PER_BIT;
    nextHop = samplesPerHop;
    dc = -1.0f;
  }

  // Reads the frame that ends at this hop. Returns false if it doesn't start with a clean sync.
  bool readFrame(int order, int tier, FrameCandidate* c) {
    const float* h = history[order][tier];
    uint32_t first = hopCount - (FRAME_BITS - 1) * HOPS_PER_BIT; // hop where bit 0 ended
    for (int b = 0; b < 12; b++) {                                // expects 1010 1010 1010
      float v = h[(first + b * HOPS_PER_BIT) % HISTORY_HOPS];
      if ((b & 1) == 0 ? (v < SYNC_MIN) : (v > -SYNC_MIN)) return false;
    }
    float total = 0;
    memset(c->packet, 0, 7);
    for (int b = 0; b < FRAME_BITS; b++) {
      float v = h[(first + b * HOPS_PER_BIT) % HISTORY_HOPS];
      c->bits[b] = v;
      total += fabsf(v);
      if (b >= 4 && v > 0) c->packet[(b - 4) / 8] |= 0x80 >> ((b - 4) % 8);
    }
    c->contrast = total / FRAME_BITS;
    if (c->contrast < MIN_CONTRAST) return false;
    c->crcOk = (computeCRC8(&c->packet[1], 5) == c->packet[6]);
    c->isTier1 = (tier == 0);
    c->swapped = (order == 1);
    return true;
  }

  DecodeResult endHop() {
    int slot = hopCount % HOPS_PER_BIT;
    float mag[2][4];
    for (int o = 0; o < 2; o++) {
      for (int t = 0; t < 4; t++) {
        hopRe[o][t][slot] = sumRe[o][t];
        hopIm[o][t][slot] = sumIm[o][t];
        sumRe[o][t] = sumIm[o][t] = 0;
        float re = 0, im = 0;
        for (int k = 0; k < HOPS_PER_BIT; k++) { re += hopRe[o][t][k]; im += hopIm[o][t][k]; }
        mag[o][t] = sqrtf(re * re + im * im);
        float amp = 2.0f * mag[o][t] / (samplesPerHop * HOPS_PER_BIT);
        if (hopCount > 2 * HOPS_PER_BIT && amp > meter[t]) meter[t] = amp;
      }
      for (int tier = 0; tier < 2; tier++) {
        float m0 = mag[o][2 * tier], m1 = mag[o][2 * tier + 1];
        history[o][tier][hopCount % HISTORY_HOPS] = (m1 - m0) / (m1 + m0 + 1e-6f);
      }
    }
    for (int t = 0; t < 4; t++) {   // keep oscillators at unit length
      float g = 1.0f / sqrtf(oscCos[t] * oscCos[t] + oscSin[t] * oscSin[t]);
      oscCos[t] *= g; oscSin[t] *= g;
    }

    if (hopCount >= HISTORY_HOPS) {
      static FrameCandidate c;
      for (int o = 0; o < 2; o++) {
        for (int tier = 0; tier < 2; tier++) {
          if (!readFrame(o, tier, &c)) continue;
          // a good CRC always beats a bad one; otherwise the clearer frame wins
          bool better = (settle == 0) || (c.crcOk && !best.crcOk) ||
                        (c.crcOk == best.crcOk && c.contrast > best.contrast);
          if (better) best = c;
          if (settle == 0) settle = SETTLE_HOPS + 1;
        }
      }
    }
    hopCount++;

    if (settle > 0 && --settle == 0) {
      isTier1 = best.isTier1;
      if (!best.crcOk) return DEC_CRC_FAIL;
      memcpy(packet, best.packet, 7);
      swapped = best.swapped;
      contrast = best.contrast;
      return DEC_OK;
    }
    return DEC_NONE;
  }

  // Feed an even number of raw 12-bit samples. Stops early once a packet is decoded.
  DecodeResult feed(const uint16_t* raw, int n) {
    DecodeResult result = DEC_NONE;
    for (int i = 0; i + 1 < n; i += 2) {
      if (dc < 0) dc = raw[i];
      float x[2];
      for (int j = 0; j < 2; j++) {
        dc += ((float)raw[i + j] - dc) * (1.0f / 4096.0f);
        x[j] = (float)raw[i + j] - dc;
      }
      for (int j = 0; j < 2; j++) {
        float a = x[j], b = x[1 - j];
        for (int t = 0; t < 4; t++) {
          float c = oscCos[t], s = oscSin[t];
          sumRe[0][t] += a * c;  sumIm[0][t] += a * s;
          sumRe[1][t] += b * c;  sumIm[1][t] += b * s;
          oscCos[t] = c * stepCos[t] - s * stepSin[t];
          oscSin[t] = s * stepCos[t] + c * stepSin[t];
        }
      }
      sampleInHop += 2;
      if ((float)sampleInHop >= nextHop) {
        nextHop += samplesPerHop - (float)sampleInHop;
        sampleInHop = 0;
        DecodeResult r = endHop();
        if (r == DEC_OK) return r;
        if (r != DEC_NONE) result = r;
      }
    }
    return result;
  }
};
// DSP-CORE-END

#define ADC_FRAME_BYTES 1024   // 512 samples, about 6 ms
adc_continuous_handle_t adcHandle = NULL;
AcousticDecoder decoder;
float measuredRate = 0;        // real ADC sample rate in Hz, 0 = mic ADC not working

bool readAdcBlock(uint16_t* out, int* count) {
  static uint8_t raw[ADC_FRAME_BYTES];
  uint32_t got = 0;
  *count = 0;
  if (adc_continuous_read(adcHandle, raw, sizeof(raw), &got, 100) != ESP_OK) return false;
  const adc_digi_output_data_t* d = (const adc_digi_output_data_t*)raw;
  *count = got / sizeof(adc_digi_output_data_t);
  for (int i = 0; i < *count; i++) out[i] = d[i].type1.data;
  return *count > 0;
}

// Starts the mic ADC, measures its true sample rate, and prints a mic report.
bool setupMicAdc() {
  adc_continuous_handle_cfg_t hc = {};
  hc.max_store_buf_size = ADC_FRAME_BYTES * 16;
  hc.conv_frame_size = ADC_FRAME_BYTES;
  if (adc_continuous_new_handle(&hc, &adcHandle) != ESP_OK) return false;

  adc_digi_pattern_config_t pat = {};
  pat.atten = ADC_ATTEN_DB_12;
  pat.channel = ADC_CHANNEL_6;   // GPIO 34
  pat.unit = ADC_UNIT_1;
  pat.bit_width = SOC_ADC_DIGI_MAX_BITWIDTH;
  adc_continuous_config_t cfg = {};
  cfg.pattern_num = 1;
  cfg.adc_pattern = &pat;
  cfg.sample_freq_hz = ADC_REQUEST_HZ;
  cfg.conv_mode = ADC_CONV_SINGLE_UNIT_1;
  cfg.format = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
  if (adc_continuous_config(adcHandle, &cfg) != ESP_OK) return false;
  if (adc_continuous_start(adcHandle) != ESP_OK) return false;

  static uint16_t block[ADC_FRAME_BYTES / 2];
  int n = 0;
  for (int i = 0; i < 20; i++) readAdcBlock(block, &n);  // let it settle
  int64_t t0 = esp_timer_get_time(), t1 = t0;
  uint32_t total = 0, lo = 4095, hi = 0;
  uint64_t sum = 0;
  while (t1 - t0 < 1000000) {
    if (!readAdcBlock(block, &n)) break;
    t1 = esp_timer_get_time();
    total += n;
    for (int i = 0; i < n; i++) {
      sum += block[i];
      if (block[i] < lo) lo = block[i];
      if (block[i] > hi) hi = block[i];
    }
  }
  adc_continuous_stop(adcHandle);
  if (total == 0 || t1 - t0 < 900000) return false;
  measuredRate = (float)total * 1.0e6f / (float)(t1 - t0);
  uint32_t mean = (uint32_t)(sum / total);
  Serial.printf("[MIC ] rate %.0f Hz, rest level %lu, swing %lu counts\n",
                measuredRate, (unsigned long)mean, (unsigned long)(hi - lo));
  if (mean < 300 || mean > 3700) Serial.println("[MIC ] CHECK WIRING: OUT should rest near 1.25 V (roughly 1400-1600)");
  if (measuredRate < 45000.0f) { measuredRate = 0; return false; } // too slow for 19.5 kHz
  return true;
}

void flash(int pin) {
  digitalWrite(pin, HIGH);
  delay(400);
  digitalWrite(pin, LOW);
}

void startListening() {
  decoder.reset(measuredRate);
  adc_continuous_flush_pool(adcHandle);
  adc_continuous_start(adcHandle);
}

// one character per bit: digit = heard as 1 (0-9 clarity), '-' = clear 0, '_' = unclear 0
void printBits(const float* bits) {
  Serial.print("    bits:");
  for (int b = 0; b < FRAME_BITS; b++) {
    if (b == 4 || (b > 4 && (b - 4) % 8 == 0)) Serial.print(' ');
    float v = bits[b];
    int d = min(9, (int)(fabsf(v) * 10));
    Serial.print(v > 0 ? (char)('0' + d) : (d >= 5 ? '-' : '_'));
  }
  Serial.println();
}

int payments = 0, damaged = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  Serial.println("\nMicrophone test v2 starting...");
  if (!setupMicAdc()) {
    Serial.println("Could not read the microphone pin. Send this screen to Claude.");
    while (true) delay(1000);
  }
  Serial.println("Listening. Clap first, then play the payment sound from the phone.");
  startListening();
}

void loop() {
  static uint16_t block[ADC_FRAME_BYTES / 2];
  static uint32_t lastPrint = 0;
  static uint16_t lo = 4095, hi = 0;
  int n = 0;
  if (!readAdcBlock(block, &n)) return;
  for (int i = 0; i < n; i++) {
    if (block[i] < lo) lo = block[i];
    if (block[i] > hi) hi = block[i];
  }

  DecodeResult r = decoder.feed(block, n);
  if (r != DEC_NONE) {
    adc_continuous_stop(adcHandle);
    const char* band = decoder.isTier1 ? "silent 18.5/19.5 kHz" : "audible 3.2/4.0 kHz";
    const FrameCandidate& c = decoder.best;
    if (r == DEC_OK) {
      payments++;
      const uint8_t* p = decoder.packet;
      Serial.printf("\n>>> PAYMENT SOUND UNDERSTOOD: Rs.%u, counter %u, code %02X%02X\n",
                    p[1], (p[2] << 8) | p[3], p[4], p[5]);
      Serial.printf("    band: %s, clarity %d%%, sample order %s\n",
                    band, (int)(decoder.contrast * 100), decoder.swapped ? "swapped" : "normal");
      printBits(c.bits);
      flash(LED_GREEN_PIN);
    } else {
      damaged++;
      Serial.printf("\n--- Heard a payment sound but it was damaged (%s)\n", band);
      Serial.printf("    bytes: %02X %02X %02X %02X %02X %02X %02X  clarity %d%%  order %s\n",
                    c.packet[0], c.packet[1], c.packet[2], c.packet[3], c.packet[4],
                    c.packet[5], c.packet[6], (int)(c.contrast * 100), c.swapped ? "swapped" : "normal");
      printBits(c.bits);
      flash(LED_RED_PIN);
    }
    Serial.printf("    score so far: %d understood, %d damaged\n\n", payments, damaged);
    startListening();
  }

  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    Serial.printf("low %4d high %4d | 3.2k:%4d  4.0k:%4d | 18.5k:%4d  19.5k:%4d\n", lo, hi,
                  (int)decoder.meter[2], (int)decoder.meter[3],
                  (int)decoder.meter[0], (int)decoder.meter[1]);
    for (int t = 0; t < 4; t++) decoder.meter[t] = 0;
    lo = 4095; hi = 0;
  }
}