// BƯỚC 9: thử màn hình OLED (chỉ dùng ở Gateway)
// VCC -> 3V3, GND -> GND, SCL -> D22, SDA -> D21
// Cần cài thư viện: U8g2
#include <Wire.h>
#include <U8g2lib.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C man(U8G2_R0, U8X8_PIN_NONE);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(500);
  Serial.println("\nBUOC 9: OLED");
  bool thay = false;
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf("Thay thiet bi I2C o dia chi 0x%02X\n", a); thay = true; }
  }
  if (!thay) Serial.println("KHONG THAY MAN HINH: xem lai SDA, SCL, VCC, GND");
  man.begin();
}

void loop() {
  man.clearBuffer();
  man.setFont(u8g2_font_ncenB10_tr);
  man.drawStr(10, 25, "OLED CHAY OK");
  man.setCursor(10, 50);
  man.print(millis() / 1000);
  man.print(" giay");
  man.sendBuffer();
  delay(500);
}
