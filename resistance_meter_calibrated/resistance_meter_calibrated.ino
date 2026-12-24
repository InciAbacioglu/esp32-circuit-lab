
#include <Arduino.h>
#include "driver/adc.h"
#include "esp_adc_cal.h" 

#define ADC_CHANNEL   ADC1_CHANNEL_6   // GPIO34
#define ADC_UNIT      ADC_UNIT_1
#define ADC_ATTEN     ADC_ATTEN_DB_11  // ~0–3.3V
#define ADC_WIDTH     ADC_WIDTH_BIT_12

const float VIN_V     = 3.30f;      
const float R_REF_OHM = 10000.0f;    


const float CAL_K     = 1.000f;

const int   NSAMPLES  = 101;         // median/trim için tek sayı
const int   TRIM_K    = 10;          // uçları at

esp_adc_cal_characteristics_t adc_chars;

static uint16_t readRaw() {
  return adc1_get_raw(ADC_CHANNEL); // 0..4095
}

static float readVout_V() {
  static uint16_t buf[NSAMPLES];
  for (int i = 0; i < NSAMPLES; i++) {
    buf[i] = readRaw();
    delayMicroseconds(500);
  }

  for (int i = 1; i < NSAMPLES; i++) {
    uint16_t key = buf[i];
    int j = i - 1;
    while (j >= 0 && buf[j] > key) { buf[j+1] = buf[j]; j--; }
    buf[j+1] = key;
  }
  // trimmed mean
  uint32_t sum = 0;
  int used = 0;
  for (int i = TRIM_K; i < NSAMPLES - TRIM_K; i++) { sum += buf[i]; used++; }
  uint16_t trimmedRaw = sum / used;

  // efuse kalibrasyonla milivolta çevir
  uint32_t mv = esp_adc_cal_raw_to_voltage(trimmedRaw, &adc_chars);
  return mv / 1000.0f; // V
}

void setup() {
  Serial.begin(115200);
  delay(250);

  adc1_config_width(ADC_WIDTH);
  adc1_config_channel_atten(ADC_CHANNEL, ADC_ATTEN);

  esp_adc_cal_value_t cal_type = esp_adc_cal_characterize(
      ADC_UNIT, ADC_ATTEN, ADC_WIDTH, 1100, &adc_chars);

  Serial.println("\n[R_REF USTTE] R_eq olcumu (sade)");
  Serial.print("VIN="); Serial.print(VIN_V, 4);
  Serial.print(" V, R_REF="); Serial.print(R_REF_OHM, 2);
  Serial.print(" ohm, CAL_K="); Serial.println(CAL_K, 6);
}

void loop() {
  float vout = readVout_V();

  // Kenar kontrol
  if (vout <= 0.0005f) {
    Serial.println("R_eq ~ 0 ohm");
    delay(600);
    return;
  }
  if (vout >= VIN_V - 0.0005f) {
    Serial.println("R_eq cok yuksek");
    delay(600);
    return;
  }



  float req = (R_REF_OHM * vout) / (VIN_V - vout);
  req *= CAL_K; 

  Serial.print("R_eq=");
  Serial.print(req, 2);
  Serial.println(" ohm");

  delay(600);
}
