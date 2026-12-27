// BƯỚC 4: thử còi 5V kích mức thấp qua transistor S8050
// Còi: VCC -> 5V, GND -> GND, I/O -> cực C của S8050
// S8050: E -> GND, B -> 1.2k -> D27
const int COI = 27;

void setup() {
  pinMode(COI, OUTPUT);
  digitalWrite(COI, LOW);
  Serial.begin(115200);
  delay(500);
  Serial.println("\nBUOC 4: coi keu 0.2 giay, im 3 giay");
}

void loop() {
  Serial.println("KEU");
  digitalWrite(COI, HIGH);
  delay(200);
  Serial.println("IM");
  digitalWrite(COI, LOW);
  delay(3000);
}
