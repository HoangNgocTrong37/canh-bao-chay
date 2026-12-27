// BƯỚC 6: hai bộ LoRa gửi tin cho nhau. Nạp CÙNG chương trình này vào cả hai ESP32.
// Phải gắn ăng-ten trước. Đặt hai bộ cách nhau ít nhất 1 m.
// Cần cài thư viện: RadioLib
#include <SPI.h>
#include <RadioLib.h>

const int NSS_ = 5, DIO0_ = 16, RST_ = 17;
SX1278 radio = new Module(NSS_, DIO0_, RST_, RADIOLIB_NC);

uint32_t lanGui = 0;
int so = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  SPI.begin(18, 19, 23, NSS_);
  Serial.println("\nBUOC 6: LoRa gui - nhan");
  int r;
#if RADIOLIB_VERSION_MAJOR >= 8
  ConfigLoRa_t c;
  c.frequency = 433920000;
  c.bandwidth = 125000;
  c.spreadingFactor = 9;
  c.codingRate = 5;
  c.syncWord = 0x12;
  c.power = 10;
  c.preambleLength = 8;
  r = radio.begin(c);
#else
  r = radio.begin(433.92, 125.0, 9, 5, 0x12, 10, 8);
#endif
  if (r != RADIOLIB_ERR_NONE) {
    Serial.printf("LoRa KHONG CHAY, ma loi %d. Chay lai Thu_5_LoRa de xem day.\n", r);
    while (true) delay(1000);
  }
  Serial.println("LoRa san sang");
  radio.startReceive();
  lanGui = millis() + esp_random() % 2000;
}

void loop() {
  // DIO0 lên mức cao khi nhận xong một gói
  if (digitalRead(DIO0_) == HIGH) {
    String s;
    int r = radio.readData(s);
    if (r == RADIOLIB_ERR_NONE)
      Serial.printf("NHAN: %s   RSSI %.0f dBm   SNR %.1f dB\n", s.c_str(), radio.getRSSI(), radio.getSNR());
    else
      Serial.printf("Goi hong, ma %d\n", r);
    radio.startReceive();
  }
  // Mỗi 3 đến 4 giây gửi một tin
  if ((int32_t)(millis() - lanGui) >= 0) {
    String s = "Xin chao so " + String(++so);
    int r = radio.transmit(s);
    Serial.printf("GUI : %s   %s\n", s.c_str(), r == RADIOLIB_ERR_NONE ? "xong" : "LOI");
    radio.startReceive();
    lanGui = millis() + 3000 + esp_random() % 1000;
  }
}
