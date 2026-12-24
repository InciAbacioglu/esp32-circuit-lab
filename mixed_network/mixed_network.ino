// Mixed network @ rows 30–42 (F–J tarafı)
// 3.3V ─ R1 ─ a(row30) ─┬─ R2 ─ b(row34) ─ R4 ─ GND
//                        └─ R3 ─ c(row38) ─ (R5||R6) ─ d(row42) ─ R7 ─ GND
// ADC: Va=GPIO34, Vb=GPIO35, Vc=GPIO32, Vd=GPIO33

#include <Arduino.h>

const int PIN_VA = 34;
const int PIN_VB = 35;
const int PIN_VC = 32;
const int PIN_VD = 33;

const float V_IN  = 3.30;      // ESP32 3V3
const int   NSAMP = 64;        // ortalama örnek
const float CALIB = 1.00;      // küçük düzeltme (0.98..1.02)

const float R1 = 330.0;        // ohm
const float R2 = 330000.0;     // 330 kΩ
const float R3 = 100.0;        // ohm
const float R4 = 2700.0;       // ohm
const float R5 = 2700.0;       // ohm
const float R6 = 2700.0;       // ohm
const float R7 = 100.0;        // ohm

float readV(int pin){
  uint32_t s=0;
  for(int i=0;i<NSAMP;i++){ s += analogRead(pin); delayMicroseconds(150); }
  float raw = s / (float)NSAMP;              // 0..4095
  return (raw/4095.0f) * V_IN * CALIB;       // Volt
}

void setup(){
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VA, ADC_11db);
  analogSetPinAttenuation(PIN_VB, ADC_11db);
  analogSetPinAttenuation(PIN_VC, ADC_11db);
  analogSetPinAttenuation(PIN_VD, ADC_11db);
  Serial.println("\nMixed network ölçüm (R1=330, R2=330k, R3=100, R4=R5=R6=2.7k, R7=100, V=3.3V)");
  Serial.println("ADC: Va=34  Vb=35  Vc=32  Vd=33\n");
}

void loop(){
  // Düğüm gerilimleri
  float Va = readV(PIN_VA);
  float Vb = readV(PIN_VB);
  float Vc = readV(PIN_VC);
  float Vd = readV(PIN_VD);

  // Akımlar
  float I1 = (V_IN - Va) / R1;             // R1 üzerindeki akım (kaynak akımı)
  float I2 = (Va - Vb) / R2;               // Üst kol (R2)
  float Req56 = 1.0f / (1.0f/R5 + 1.0f/R6);
  float I3 = (Va - Vc) / R3;               // Alt kol (R3)
  float Ikapan = I2 + I3;

  // Gerilim düşümleri
  float VR1 = V_IN - Va;
  float VR2 = Va - Vb;
  float VR4 = Vb - 0.0f;
  float VR3 = Va - Vc;
  float VR56 = Vc - Vd;     // R5 ve R6 aynı
  float VR7 = Vd - 0.0f;

  // Paralel koldaki akım dağılımı
  float I5 = VR56 / R5;
  float I6 = VR56 / R6;
  float I7 = VR7 / R7;

  // Güçler (W)
  auto Pw = [](float V, float R){ return (V*V)/R; };
  float PR1 = Pw(VR1, R1);
  float PR2 = Pw(VR2, R2);
  float PR3 = Pw(VR3, R3);
  float PR4 = Pw(VR4, R4);
  float PR5 = Pw(VR56, R5);
  float PR6 = Pw(VR56, R6);
  float PR7 = Pw(VR7, R7);

  // Eşdeğer direnç (toplam)
  float Req_total = V_IN / I1;

  // Yazdır
  Serial.println();
  Serial.printf("Va=%.3f V  Vb=%.3f V  Vc=%.3f V  Vd=%.3f V\n", Va, Vb, Vc, Vd);
  Serial.printf("I1=%.3f mA  I2=%.3f mA  I3=%.3f mA  (I2+I3=%.3f mA)\n",
                I1*1000, I2*1000, I3*1000, Ikapan*1000);
  Serial.printf("VR1=%.3f V  VR2=%.3f V  VR3=%.3f V  VR5/6=%.3f V  VR7=%.3f V\n",
                VR1, VR2, VR3, VR56, VR7);
  Serial.printf("I5=%.3f mA  I6=%.3f mA  I7=%.3f mA  (Req56=%.1f ohm)\n",
                I5*1000, I6*1000, I7*1000, Req56);
  Serial.printf("PR1=%.3f mW  PR2=%.3f mW  PR3=%.3f mW  PR4=%.3f mW  PR5=%.3f mW  PR6=%.3f mW  PR7=%.3f mW\n",
                PR1*1000, PR2*1000, PR3*1000, PR4*1000, PR5*1000, PR6*1000, PR7*1000);
  Serial.printf("Req(total)=%.1f ohm\n", Req_total);

  delay(900);
}
