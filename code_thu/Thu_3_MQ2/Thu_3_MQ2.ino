// BƯỚC 3: thử cảm biến khí MQ-2
// VCC -> 5V (VIN), GND -> GND, DO để trống
// AO -> 15k -> D34, và D34 -> 10k -> GND.  KHÔNG nối thẳng AO vào D34.
const int CHAN = 34;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  delay(500);
  Serial.println("\nBUOC 3: MQ-2 (de nong it nhat 5 phut roi hay xem so)");
}

void loop() {
  long tong = 0;
  for (int i = 0; i < 20; i++) { tong += analogReadMilliVolts(CHAN); delay(5); }
  float vChan = tong / 20.0 / 1000.0;   // điện áp tại chân D34
  float vAO = vChan / 0.4;              // điện áp thật ở chân AO
  Serial.printf("Tai D34: %.2f V   Tai AO: %.2f V", vChan, vAO);
  if (vChan > 2.4) Serial.print("   <- QUA CAO, rut day D34 va xem lai 2 dien tro");
  Serial.println();
  delay(1000);
}
