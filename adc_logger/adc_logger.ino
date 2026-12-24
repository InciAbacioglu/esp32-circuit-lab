const float a0 = 0.082;
const float a1 = 0.000907;
const float a2 = -0.0000000291;

const int NUM_NODES   = 6;
const int NUM_SAMPLES = 100;

// ADC1 pins
//int adcPins[NUM_NODES] = {36, 39, 34, 35, 32, 33};

// ADC2 pins
int adcPins[NUM_NODES] = {25, 26, 27, 14, 12, 13};

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Serial.println("node,raw,calibrated_voltage");
}

void loop() {
  for (int k = 0; k < NUM_NODES; k++) {
    long sum = 0;

    for (int i = 0; i < NUM_SAMPLES; i++) {
      sum += analogRead(adcPins[k]);
      delay(2);
    }

    float raw = sum / 100.0;
    float cal = a0 + a1 * raw + a2 * raw * raw;

    Serial.print(k);
    Serial.print(",");
    Serial.print(raw);
    Serial.print(",");
    Serial.println(cal, 4);
  }

  delay(2000);
}
