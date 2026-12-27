// SongLoRa.h - Điều khiển module SX1278 Ra-02 qua thư viện RadioLib
// Chỉ dùng chân DIO0 (báo phát xong, nhận xong, quét kênh xong), không cần DIO1.
// Tệp này phải GIỐNG HỆT nhau trong hai thư mục NutPhong và Gateway.
#pragma once
#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

constexpr int LORA_NSS = 5, LORA_SCK = 18, LORA_MISO = 19, LORA_MOSI = 23;
constexpr int LORA_RST = 17, LORA_DIO0 = 16;

class SongLoRa {
 public:
  bool khoiDong() {
    if (!daMoSpi_) { SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS); daMoSpi_ = true; }
    // Tham số ở Bảng 2.7: 433,92 MHz; 125 kHz; SF9; CR 4/5; 10 dBm; preamble 8
#if RADIOLIB_VERSION_MAJOR >= 8
    ConfigLoRa_t c;
    c.frequency = 433920000;
    c.bandwidth = 125000;
    c.spreadingFactor = 9;
    c.codingRate = 5;
    c.syncWord = 0x12;
    c.power = 10;
    c.preambleLength = 8;
    int r = radio_.begin(c);
#else
    int r = radio_.begin(433.92, 125.0, 9, 5, 0x12, 10, 8);
#endif
    if (r == RADIOLIB_ERR_NONE) r = radio_.setCRC(true);
    ok_ = (r == RADIOLIB_ERR_NONE);
    maLoi_ = r;
    return ok_;
  }
  bool ok() const { return ok_; }
  int maLoi() const { return maLoi_; }
  int phienBanChip() { return radio_.getChipVersion(); }     // SX1278 trả về 0x12

  // Quét kênh (CAD). Trả về true nếu đang có thiết bị LoRa khác phát.
  bool kenhBan() {
    if (radio_.startChannelScan() != RADIOLIB_ERR_NONE) return false;
    choDio0(60);
    bool ban = radio_.getChannelScanResult() == RADIOLIB_LORA_DETECTED;
    radio_.standby();
    return ban;
  }

  bool phat(const uint8_t *b, size_t n) {
    if (radio_.startTransmit(b, n) != RADIOLIB_ERR_NONE) { ok_ = false; return false; }
    bool xong = choDio0(500);                                // gói 20 byte mất khoảng 185 ms
    radio_.finishTransmit();
    if (!xong) ok_ = false;
    return xong;
  }

  void batThu() { if (radio_.startReceive() != RADIOLIB_ERR_NONE) ok_ = false; }
  void nghi() { radio_.standby(); }

  // Chờ gói tối đa choMs. Trả về số byte nhận được, 0 nếu không có gói hợp lệ.
  size_t thu(uint8_t *b, size_t toiDa, uint32_t choMs) {
    if (!choDio0(choMs)) return 0;
    size_t n = radio_.getPacketLength();
    uint8_t tam[256];
    int r = radio_.readData(tam, n);
    rssi = (int)lroundf(radio_.getRSSI());
    snr = radio_.getSNR();
    radio_.startReceive();
    if (r != RADIOLIB_ERR_NONE || n == 0 || n > toiDa) return 0;   // gồm cả gói sai CRC
    memcpy(b, tam, n);
    return n;
  }

  uint32_t ms() { return millis(); }
  void cho(uint32_t t) { vTaskDelay(pdMS_TO_TICKS(t)); }
  uint32_t ngauNhien(uint32_t a, uint32_t b) { return a + esp_random() % (b - a + 1); }

  int rssi = 0;
  float snr = 0;

 private:
  bool choDio0(uint32_t choMs) {
    uint32_t t = millis();
    while (digitalRead(LORA_DIO0) == LOW) {
      if (millis() - t >= choMs) return false;
      vTaskDelay(1);
    }
    return true;
  }
  SX1278 radio_ = new Module(LORA_NSS, LORA_DIO0, LORA_RST, RADIOLIB_NC);
  bool ok_ = false, daMoSpi_ = false;
  int maLoi_ = 0;
};
