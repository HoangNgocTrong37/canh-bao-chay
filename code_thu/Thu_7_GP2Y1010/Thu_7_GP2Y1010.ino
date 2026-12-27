// BƯỚC 7: thử cảm biến khói bụi GP2Y1010AU0F (đếm theo SỐ chân, không theo màu dây)
// Chân 1 -> 150 ohm -> 5V, và chân 1 -> tụ 220uF (+) -> GND
// Chân 2, 4 -> GND     Chân 6 -> 5V
// Chân 3 -> cực C của S8050; E -> GND; B -> 1.2k -> D32
// Chân 5 -> 10k -> D33, và D33 -> 15k -> GND
const int LED_ = 32, VO = 33;

float doMotXung() {
  uint32_t t0 = micros();
  digitalWrite(LED_, HIGH);
  while (micros() - t0 < 280) {}
  uint32_t mv = analogReadMilliVolts(VO);
  while (micros() - t0 < 320) {}
  digitalWrite(LED_, LOW);
  delay(10);
  return mv / 1000.0 / 0.6;             // điện áp thật ở chân 5
}

void setup() {
  pinMode(LED_, OUTPUT);
  digitalWrite(LED_, LOW);              // không để LED sáng liên tục
  Serial.begin(115200);
  analogReadResolution(12);
  delay(500);
  Serial.println("\nBUOC 7: GP2Y1010");
}

void loop() {
  float tong = 0;
  for (int i = 0; i < 20; i++) tong += doMotXung();
  Serial.printf("Vo = %.2f V\n", tong / 20);
  delay(500);
}
