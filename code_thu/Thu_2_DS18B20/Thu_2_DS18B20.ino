// BƯỚC 2: thử cảm biến nhiệt độ DS18B20
// Đỏ -> 3V3, đen -> GND, vàng -> D4, điện trở 4.7k nối giữa D4 và 3V3
// Cần cài thư viện: OneWire, DallasTemperature
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire day(4);
DallasTemperature cb(&day);

void setup() {
  Serial.begin(115200);
  delay(500);
  cb.begin();
  Serial.println("\nBUOC 2: DS18B20");
}

void loop() {
  cb.requestTemperatures();
  float t = cb.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) {
    Serial.println("KHONG THAY CAM BIEN: xem lai day vang, dien tro 4.7k, nguon 3V3");
    cb.begin();
  } else {
    Serial.printf("Nhiet do: %.2f do C\n", t);
  }
  delay(1000);
}
