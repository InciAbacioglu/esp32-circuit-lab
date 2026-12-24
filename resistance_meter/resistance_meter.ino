#include <driver/adc.h>

const int   ADC_PIN   = 34;         // GPIO34
const float VIN       = 3.30;       // 3V3 besleme 
const float R_REF     = 10000.0;    // 10k referans
const int   NSAMPLES  = 100;        // ortalama

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);              // 0..4095
  analogSetAttenuation(ADC_11db);        // 0..~3.3V aralığı
  delay(200);
}

void loop() {
  uint32_t sum = 0;
  for (int i=0; i<NSAMPLES; i++) {
    sum += analogRead(ADC_PIN);
    delay(2);
  }
  float raw   = sum / float(NSAMPLES);
  float vout  = (raw / 4095.0f) * VIN;

  // Kenar durumları koru
  float rpar  = (vout >= VIN*0.999) ? INFINITY :
                (vout <= 0.0f)      ? 0.0f :
                (vout * R_REF) / (VIN - vout);

  Serial.print("raw=");   Serial.print(raw, 1);
  Serial.print("  Vout=");Serial.print(vout, 4); Serial.print(" V");
  Serial.print("  Rpar=");Serial.print(rpar, 1); Serial.println(" ohm");

  delay(500);
}