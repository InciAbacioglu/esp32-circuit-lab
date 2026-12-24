// ===== DEVRE 1 – SERI (R1=1k, R2=560, R3=2.2k, VIN=3.3V) =====
// Iki dugumu ayni anda olc: GPIO34 -> Va, GPIO35 -> Vb
// Sema: 3V3 -- R1 --[Va]-- R2 --[Vb]-- R3 -- GND

#include <Arduino.h>
#include "driver/adc.h"
#include "esp_adc_cal.h"

#define ADC_UNIT       ADC_UNIT_1
#define ADC_WIDTH_BITS ADC_WIDTH_BIT_12
#define ADC_ATTEN_DB   ADC_ATTEN_DB_11
#define CH_VA          ADC1_CHANNEL_6   // GPIO34
#define CH_VB          ADC1_CHANNEL_7   // GPIO35

// --- Devre sabitleri (etiket degil, olctugun degerle güncelleyebilirsin) ---
const float VIN_V  = 3.300f;
const float R1_OHM = 1000.0f;
const float R2_OHM = 560.0f;
const float R3_OHM = 2200.0f;

// --- Ornekleme/filtre ---
const int   NSAMPLES = 101;   // median/trim icin tek sayi
const int   TRIM_K   = 10;    // en kucuk/en buyuk K degeri at

esp_adc_cal_characteristics_t adc_chars;

// ---- once struct ----
struct SeriesResult {
  float Rt, I;
  float VR1, VR2, VR3;
  float Va, Vb;
  float PR1, PR2, PR3;
};

// ---- fonksiyonlar ----
static inline uint16_t readRaw(adc1_channel_t ch) { return adc1_get_raw(ch); }

static float readV_V(adc1_channel_t ch) {
  static uint16_t buf[NSAMPLES];
  for (int i = 0; i < NSAMPLES; i++) { buf[i] = readRaw(ch); delayMicroseconds(500); }
  for (int i = 1; i < NSAMPLES; i++) { uint16_t k=buf[i]; int j=i-1; while (j>=0 && buf[j]>k){buf[j+1]=buf[j]; j--;} buf[j+1]=k; }
  uint32_t sum = 0; int used = 0;
  for (int i = TRIM_K; i < NSAMPLES - TRIM_K; i++) { sum += buf[i]; used++; }
  uint16_t trimmedRaw = sum / used;
  uint32_t mv = esp_adc_cal_raw_to_voltage(trimmedRaw, &adc_chars); // 2 argümanlı API
  return mv / 1000.0f;
}

static SeriesResult analytic() {
  SeriesResult s{};
  s.Rt  = R1_OHM + R2_OHM + R3_OHM;
  s.I   = VIN_V / s.Rt;
  s.VR1 = s.I * R1_OHM;
  s.VR2 = s.I * R2_OHM;
  s.VR3 = s.I * R3_OHM;
  s.Va  = VIN_V - s.VR1;
  s.Vb  = VIN_V - (s.VR1 + s.VR2);
  s.PR1 = s.I * s.VR1;  // = I^2*R1 = VR1^2/R1
  s.PR2 = s.I * s.VR2;
  s.PR3 = s.I * s.VR3;
  return s;
}

void setup() {
  Serial.begin(115200);
  delay(300);

  adc1_config_width(ADC_WIDTH_BITS);
  adc1_config_channel_atten(CH_VA, ADC_ATTEN_DB);
  adc1_config_channel_atten(CH_VB, ADC_ATTEN_DB);

  esp_adc_cal_value_t cal_type = esp_adc_cal_characterize(
      ADC_UNIT, ADC_ATTEN_DB, ADC_WIDTH_BITS, 1100, &adc_chars);

  Serial.println("\n=== DEVRE 1 (Seri) – Eszamanli Olcum (GPIO34=Va, GPIO35=Vb) ===");
  Serial.printf("VIN=%.4f V, R1=%.0fΩ, R2=%.0fΩ, R3=%.0fΩ\n", VIN_V, R1_OHM, R2_OHM, R3_OHM);
  Serial.printf("Calibrasyon: %s\n",
    cal_type==ESP_ADC_CAL_VAL_EFUSE_TP   ? "eFuse Two-Point" :
    cal_type==ESP_ADC_CAL_VAL_EFUSE_VREF ? "eFuse Vref" : "Default Vref=1100mV");

  auto s = analytic();
  Serial.println("\n[Analitik]");
  Serial.printf("R_toplam = %.0f Ω\n", s.Rt);
  Serial.printf("I        = %.6f A (%.6f mA)\n", s.I, s.I*1000.0f);
  Serial.printf("Va       = %.6f V,  Vb = %.6f V\n", s.Va, s.Vb);
  Serial.printf("VR1      = %.6f V,  VR2 = %.6f V,  VR3 = %.6f V\n", s.VR1, s.VR2, s.VR3);
  Serial.printf("PR1      = %.6f W,  PR2 = %.6f W,  PR3 = %.6f W\n\n", s.PR1, s.PR2, s.PR3);

  Serial.println("[Baglanti] Va->~1k->GPIO34, Vb->~1k->GPIO35, dugumlerde 100nF->GND opsiyonel; GND ortak.");
}

void loop() {
  // Ölçüm: Va ve Vb
  float Va_meas = readV_V(CH_VA);
  float Vb_meas = readV_V(CH_VB);

  // Analitik referans
  auto s = analytic();

  // Ölçümden gerilim düşümleri
  float VR1_meas = VIN_V - Va_meas;     // R1 üzeri
  float VR2_meas = Va_meas - Vb_meas;   // R2 üzeri
  float VR3_meas = Vb_meas - 0.0f;      // R3 üzeri

  // Ölçümden güçler (en sağlam yöntem: P = V^2 / R)
  float PR1_meas = (VR1_meas * VR1_meas) / R1_OHM;
  float PR2_meas = (VR2_meas * VR2_meas) / R2_OHM;
  float PR3_meas = (VR3_meas * VR3_meas) / R3_OHM;

  // Ölçüm tabanlı akım kestirimi (kontrol amaçlı)
  float I_est1 = VR1_meas / R1_OHM; // (VIN - Va)/R1
  float I_est2 = VR3_meas / R3_OHM; // Vb/R3

  // ÇIKTI
  Serial.printf("Va=%.6f V  (theor %.6f)   |   Vb=%.6f V  (theor %.6f)\n",
                Va_meas, s.Va, Vb_meas, s.Vb);

  Serial.printf("VR1=%.6f V (theor %.6f) , VR2=%.6f V (theor %.6f) , VR3=%.6f V (theor %.6f)\n",
                VR1_meas, s.VR1, VR2_meas, s.VR2, VR3_meas, s.VR3);

  Serial.printf("PR1=%.6f W (theor %.6f) , PR2=%.6f W (theor %.6f) , PR3=%.6f W (theor %.6f)\n",
                PR1_meas, s.PR1, PR2_meas, s.PR2, PR3_meas, s.PR3);

  Serial.printf("I_est1=%.6f A  I_est2=%.6f A  |  I_theor=%.6f A\n\n",
                I_est1, I_est2, s.I);

  delay(800);
}
