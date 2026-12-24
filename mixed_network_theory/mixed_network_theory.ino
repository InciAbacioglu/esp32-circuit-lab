#include <Arduino.h>
#include "driver/adc.h"
#include "esp_adc_cal.h"

// -------- Pin/ADC eşleşmeleri --------
#define CH_A  ADC1_CHANNEL_6   // GPIO34 -> a
#define CH_B  ADC1_CHANNEL_7   // GPIO35 -> b
#define CH_C  ADC1_CHANNEL_4   // GPIO32 -> c
#define CH_D  ADC1_CHANNEL_5   // GPIO33 -> d
#define ADC_BITS  ADC_WIDTH_BIT_12
#define ADC_ATT   ADC_ATTEN_DB_11   // ~0-3.3V

// -------- Devre sabitleri (senin değerlerin) --------
const float VIN_V  = 3.300f;
const float R1_OHM = 330.0f;
const float R2_OHM = 330000.0f;
const float R3_OHM = 100.0f;
const float R4_OHM = 2100.0f;
const float R5_OHM = 2100.0f;
const float R6_OHM = 2100.0f;
const float R7_OHM = 470.0f;

// -------- Örnekleme --------
const int NSAMPLES = 101;   // tek sayı (trim için)
const int TRIM_K   = 10;

esp_adc_cal_characteristics_t adc_chars;

struct Analytic {
  float Req, I1;
  float Va,Vb,Vc,Vd,Vad;
  float VR1,VR2,VR3,VR4,VR5,VR6,VR7;
  float I2,I3;
  float PR1,PR3,PR5;
};

// ---------- Yardımcılar ----------
static inline float par(float a, float b) { return (a*b)/(a+b); }

static float readV_V(adc1_channel_t ch) {
  static uint16_t buf[NSAMPLES];
  for (int i=0;i<NSAMPLES;i++){ buf[i]=adc1_get_raw(ch); delayMicroseconds(300); }
  // insertion sort
  for (int i=1;i<NSAMPLES;i++){ uint16_t k=buf[i]; int j=i-1; while(j>=0 && buf[j]>k){buf[j+1]=buf[j]; j--; } buf[j+1]=k; }
  // trimmed mean
  uint32_t sum=0; int used=0;
  for (int i=TRIM_K;i<NSAMPLES-TRIM_K;i++){ sum+=buf[i]; used++; }
  uint16_t raw = sum/used;
  uint32_t mv  = esp_adc_cal_raw_to_voltage(raw, &adc_chars); // 2 argümanlı API
  return mv/1000.0f;
}

// ---------- Analitik hesap ----------
static Analytic analytic() {
  Analytic x{};
  const float R56  = par(R5_OHM, R6_OHM);       // 1050 Ω
  const float R2p4 = R2_OHM + R4_OHM;           // 332.1 kΩ
  const float Rac  = par(R3_OHM, R2p4);         // ~96.95 Ω
  const float Rad  = Rac + R56;                 // a->d eşdeğer

  x.Req = R1_OHM + Rad + R7_OHM;
  x.I1  = VIN_V / x.Req;

  x.Va  = VIN_V - x.I1*R1_OHM;
  x.Vd  = x.I1*R7_OHM;
  const float Vac = x.I1 * Rac;
  x.Vc  = x.Va - Vac;

  x.I2  = (x.Va - x.Vc) / R2p4;                 // a->b->c kolu
  x.Vb  = x.Va - x.I2*R2_OHM;
  x.I3  = (x.Va - x.Vc) / R3_OHM;

  x.VR1 = VIN_V - x.Va;
  x.VR2 = x.Va - x.Vb;
  x.VR3 = x.Va - x.Vc;
  x.VR4 = x.Vb - x.Vc;
  x.VR5 = x.Vc - x.Vd;
  x.VR6 = x.Vc - x.Vd;
  x.VR7 = x.Vd;

  x.PR1 = x.VR1 * x.I1;
  x.PR3 = (x.VR3 * x.VR3) / R3_OHM;
  x.PR5 = (x.VR5 * x.VR5) / R5_OHM;

  x.Vad = x.Va - x.Vd;
  return x;
}

void setup() {
  Serial.begin(115200);
  delay(300);

  adc1_config_width(ADC_BITS);
  adc1_config_channel_atten(CH_A, ADC_ATT);
  adc1_config_channel_atten(CH_B, ADC_ATT);
  adc1_config_channel_atten(CH_C, ADC_ATT);
  adc1_config_channel_atten(CH_D, ADC_ATT);

  esp_adc_cal_value_t cal = esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATT, ADC_BITS, 1100, &adc_chars);

  auto a = analytic();
  Serial.println("\n=== DEVRE 3 (GPIO34=a, 35=b, 32=c, 33=d) ===");
  Serial.printf("VIN=%.3fV  R1=%.0f R2=%.0f R3=%.0f R4=%.0f R5=%.0f R6=%.0f R7=%.0f\n",
                VIN_V,R1_OHM,R2_OHM,R3_OHM,R4_OHM,R5_OHM,R6_OHM,R7_OHM);
  Serial.printf("Calibrasyon: %s\n",
    cal==ESP_ADC_CAL_VAL_EFUSE_TP?"eFuse Two-Point":
    (cal==ESP_ADC_CAL_VAL_EFUSE_VREF?"eFuse Vref":"Default 1100mV"));

  Serial.println("\n[Analitik (3.3 V)]");
  Serial.printf("Req=%.3f Ω, I1=%.6f A\n", a.Req, a.I1);
  Serial.printf("Va=%.6f, Vb=%.6f, Vc=%.6f, Vd=%.6f,  V(a-d)=%.6f\n", a.Va,a.Vb,a.Vc,a.Vd,a.Vad);
  Serial.printf("VR1=%.6f  VR2=%.6f  VR3=%.6f  VR4=%.6f  VR5=%.6f  VR6=%.6f  VR7=%.6f\n",
                a.VR1,a.VR2,a.VR3,a.VR4,a.VR5,a.VR6,a.VR7);
  Serial.printf("I2=%.6f  I3=%.6f\n", a.I2, a.I3);
  Serial.printf("PR1=%.6f  PR3=%.6f  PR5=%.6f\n\n", a.PR1, a.PR3, a.PR5);

  Serial.println("[Olcum Sonuclari]  (meas) | (theor)");
}

void loop() {
  // ---- Dört düğümü oku ----
  float Va = readV_V(CH_A);
  float Vb = readV_V(CH_B);
  float Vc = readV_V(CH_C);
  float Vd = readV_V(CH_D);

  // ---- Ölçümden gerilim düşümleri ----
  float VR1 = VIN_V - Va;
  float VR2 = Va - Vb;
  float VR3 = Va - Vc;
  float VR4 = Vb - Vc;
  float VR5 = Vc - Vd;
  float VR6 = Vc - Vd;
  float VR7 = Vd;

  // ---- Ölçümden akımlar ----
  float I1 = VR1 / R1_OHM;              // toplam akım
  float I2 = VR2 / R2_OHM;
  float I3 = VR3 / R3_OHM;

  // ---- Ölçümden güçler ----
  float PR1 = (VR1*VR1) / R1_OHM;
  float PR3 = (VR3*VR3) / R3_OHM;
  float PR5 = (VR5*VR5) / R5_OHM;

  // ---- Ölçümden eşdeğer ----
  float Req = (I1 > 1e-9f) ? (VIN_V / I1) : INFINITY;

  // ---- Analitik referans ----
  auto a = analytic();

  // ---- Çıktı ----
  Serial.printf("I1=%.6f(%.6f)  I2=%.6f(%.6f)  I3=%.6f(%.6f)\n",
                I1,a.I1, I2,a.I2, I3,a.I3);

  Serial.printf("Va=%.6f(%.6f)  Vb=%.6f(%.6f)  Vc=%.6f(%.6f)  Vd=%.6f(%.6f)\n",
                Va,a.Va, Vb,a.Vb, Vc,a.Vc, Vd,a.Vd);

  Serial.printf("VR1=%.6f(%.6f)  VR2=%.6f(%.6f)  VR3=%.6f(%.6f)\n",
                VR1,a.VR1, VR2,a.VR2, VR3,a.VR3);
  Serial.printf("VR4=%.6f(%.6f)  VR5=%.6f(%.6f)  VR6=%.6f(%.6f)  VR7=%.6f(%.6f)\n",
                VR4,a.VR4, VR5,a.VR5, VR6,a.VR6, VR7,a.VR7);

  Serial.printf("PR1=%.6f(%.6f)  PR3=%.6f(%.6f)  PR5=%.6f(%.6f)\n",
                PR1,a.PR1, PR3,a.PR3, PR5,a.PR5);

  Serial.printf("Req_meas=%.3f Ω  (Req_theor=%.3f Ω)   V(a-d)=%.6f(%.6f)\n\n",
                Req,a.Req, (Va - Vd), a.Vad);

  delay(800);
}
