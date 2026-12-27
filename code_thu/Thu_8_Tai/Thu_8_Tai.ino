// BƯỚC 8: thử đóng ngắt quạt hoặc đèn 5V
// Dùng module MOSFET: D25 -> TRIG
// Hoặc dùng S8050:    D25 -> 330 ohm -> B, E -> GND, C -> dây âm của tải, dây dương -> 5V
//                     Tải là quạt thì thêm diode 1N4007 song song, vạch về phía 5V
const int TAI = 25;

void setup() {
  pinMode(TAI, OUTPUT);
  Serial.begin(115200);
  delay(500);
  Serial.println("\nBUOC 8: tai chay 5 giay, tat 5 giay");
}

void loop() {
  Serial.println("TAI CHAY");
  digitalWrite(TAI, HIGH);
  delay(5000);
  Serial.println("TAI TAT");
  digitalWrite(TAI, LOW);
  delay(5000);
}
