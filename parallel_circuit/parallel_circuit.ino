#include <Arduino.h>
const int PIN_VA = 34;        // Va düğümü
const float VREF = 3.30;
const float R1 = 1200.0, R2 = 330.0, R3 = 2700.0;

float readV(int pin){
  uint32_t s=0; for(int i=0;i<64;i++){ s+=analogRead(pin); delayMicroseconds(150); }
  return (s/64.0f)/4095.0f * VREF;
}

void setup(){
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VA, ADC_11db);
}

void loop(){
  float Va = readV(PIN_VA);   // ~3.3 V beklenir
  float IR1 = Va / R1, IR2 = Va / R2, IR3 = Va / R3;           // A
  float PR1 = Va*Va / R1, PR2 = Va*Va / R2, PR3 = Va*Va / R3;  // W
  Serial.printf("\nVa=%.3f V\n", Va);
  Serial.printf("IR1=%.3f mA  IR2=%.3f mA  IR3=%.3f mA  (Itot=%.3f mA)\n",
                IR1*1000, IR2*1000, IR3*1000, (IR1+IR2+IR3)*1000);
  Serial.printf("PR1=%.3f mW  PR2=%.3f mW  PR3=%.3f mW\n",
                PR1*1000, PR2*1000, PR3*1000);
  delay(800);
}