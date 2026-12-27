// BƯỚC 5a: kiểm tra dây nối LoRa SX1278 (chưa phát sóng, không cần thư viện)
// MISO-D19  MOSI-D23  SCK-D18  NSS-D5  RST-D17  DIO0-D16  3V3-3V3  GND-GND
#include <SPI.h>

const int SCK_ = 18, MISO_ = 19, MOSI_ = 23, NSS_ = 5, RST_ = 17;

byte docThanhGhi(byte diaChi) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(NSS_, LOW);
  SPI.transfer(diaChi & 0x7F);
  byte v = SPI.transfer(0);
  digitalWrite(NSS_, HIGH);
  SPI.endTransaction();
  return v;
}

void setup() {
  Serial.begin(115200);
  pinMode(NSS_, OUTPUT);
  digitalWrite(NSS_, HIGH);
  pinMode(RST_, OUTPUT);
  SPI.begin(SCK_, MISO_, MOSI_, NSS_);
  delay(500);
  Serial.println();
  Serial.println("KIEM TRA LORA SX1278");
}

void loop() {
  // Khởi động lại chip rồi đọc mã phiên bản, SX1278 luôn trả về 0x12
  digitalWrite(RST_, LOW);
  delay(10);
  digitalWrite(RST_, HIGH);
  delay(20);
  byte ma = docThanhGhi(0x42);

  Serial.print("Ma chip doc duoc: 0x");
  if (ma < 16) Serial.print("0");
  Serial.print(ma, HEX);
  if (ma == 0x12) Serial.println("  -> DAU DAY DUNG");
  else if (ma == 0x00 || ma == 0xFF) Serial.println("  -> CHUA THAY CHIP: xem lai 3V3, GND, MISO, MOSI, SCK, NSS");
  else Serial.println("  -> DU LIEU SAI: day long hoac qua dai");
  delay(2000);
}
