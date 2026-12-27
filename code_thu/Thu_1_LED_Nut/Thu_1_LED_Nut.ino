// BƯỚC 1: thử ESP32, hai LED và nút nhấn
// D14 -> 330 ohm -> LED đỏ   (chân dài) -> chân ngắn xuống GND
// D13 -> 330 ohm -> LED xanh (chân dài) -> chân ngắn xuống GND
// D26 -> nút nhấn -> GND  (không cần điện trở)
// GATEWAY dùng nút ở D32 (Tắt còi) và D33 (Menu): sửa số 26 bên dưới thành 32, thử xong đổi thành 33

const int LED_DO = 14;
const int LED_XANH = 13;
const int NUT = 26;       // nút phòng: 26. Gateway: 32, rồi 33

bool nhanTruoc = false;
int soLan = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_DO, OUTPUT);
  pinMode(LED_XANH, OUTPUT);
  pinMode(NUT, INPUT_PULLUP);
  delay(500);
  Serial.println();
  Serial.println("BUOC 1: LED xanh nhap nhay, nhan nut thi LED do sang");
}

void loop() {
  // LED xanh đổi trạng thái mỗi 0,5 giây: chương trình đang chạy
  digitalWrite(LED_XANH, (millis() / 500) % 2);

  // Nhấn nút thì chân D26 xuống 0
  bool nhan = digitalRead(NUT) == LOW;
  digitalWrite(LED_DO, nhan);

  if (nhan && !nhanTruoc) {
    soLan++;
    Serial.print("Da nhan nut, lan thu ");
    Serial.println(soLan);
  }
  nhanTruoc = nhan;
  delay(20);
}
