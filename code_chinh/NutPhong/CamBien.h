// CamBien.h - Đọc DS18B20, MQ-2, GP2Y1010AU0F (mục 2.3, 2.7.2, 2.8.2)
#pragma once
#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include "CauHinh.h"
#include "ThuatToan.h"

class CamBien {
 public:
  void khoiDong() {
    pinMode(CHAN_KHOI_LED, OUTPUT);
    digitalWrite(CHAN_KHOI_LED, LOW);
    analogReadResolution(12);
    analogSetPinAttenuation(CHAN_MQ2, ADC_11db);
    analogSetPinAttenuation(CHAN_KHOI, ADC_11db);
    analogSetPinAttenuation(CHAN_NGUON, ADC_11db);
    timDs18b20();
  }

  // Một chu kỳ đo, mất khoảng 0,1 s. Gọi mỗi giây một lần.
  MauDo doMotChuKy() {
    MauDo m;
    m.ms = millis();
    m.nhietDo = docNhiet();
    m.vKhi = docKhi();
    m.vKhoi = docKhoi();
    return m;
  }

  float vNguon() { return analogReadMilliVolts(CHAN_NGUON) / 1000.0f; }

  // In kết quả kiểm tra phần cứng cho Bảng 3.1
  void inKiemTra(Print &p, const MauDo &m) {
    DeviceAddress a;
    if (ds_.getAddress(a, 0)) {
      p.print("DS18B20:  ma ROM ");
      for (uint8_t b : a) p.printf("%02X", b);
      p.printf(", CRC %s, %.2f do C\n", OneWire::crc8(a, 7) == a[7] ? "dung" : "SAI", nhietCuoi_);
    } else p.println("DS18B20:  KHONG THAY. Kiem tra day va dien tro keo len 4,7k.");
    p.printf("MQ-2:     GPIO34 = %.2f V (phai <= 2,0 V), tai chan AO = %.2f V\n", m.vKhi * TI_LE_MQ2, m.vKhi);
    p.printf("GP2Y1010: tai chan Vo = %.2f V (dua que nho vao lo cam bien thi so phai tang)\n", m.vKhoi);
    p.printf("          do rong xung LED = %lu us (yeu cau 320 +/- 20)\n", (unsigned long)xungUs_);
    p.printf("Nguon:    GPIO39 = %.2f V (co dien khoang 3,0 V; mat dien gan 0 V)\n", vNguon());
  }

 private:
  void timDs18b20() {
    ds_.begin();
    coDs_ = ds_.getAddress(diaChi_, 0);
    if (coDs_) {
      ds_.setResolution(diaChi_, 12);
      ds_.setWaitForConversion(false);
      ds_.requestTemperatures();
    }
    tTim_ = millis();
    daRaLenh_ = coDs_;
  }

  // Ra lệnh đo ở chu kỳ này, đọc kết quả ở chu kỳ sau (chuyển đổi 12 bit mất tới 750 ms)
  float docNhiet() {
    if (!coDs_) {
      if (millis() - tTim_ >= 10000) timDs18b20();           // thử tìm lại mỗi 10 s
      return NAN;
    }
    float t = daRaLenh_ ? ds_.getTempC(diaChi_) : DEVICE_DISCONNECTED_C;
    ds_.requestTemperatures();
    daRaLenh_ = true;
    // 85,00 là giá trị mặc định lúc cảm biến vừa có điện, không phải nhiệt độ thật
    bool hong = t <= -55 || t > 125 || (t == 85.0f && !(nhietCuoi_ > 80));
    if (hong) {
      if (++demLoi_ < 3 && !isnan(nhietCuoi_)) return nhietCuoi_;   // bỏ qua lỗi đọc thoáng qua
      nhietCuoi_ = NAN;
      if (demLoi_ >= 10) { coDs_ = false; demLoi_ = 0; tTim_ = millis(); }
      return NAN;
    }
    demLoi_ = 0;
    return nhietCuoi_ = t + BU_NHIET;
  }

  // Trung vị 16 mẫu. ADC đọc 0 nghĩa là đứt dây, hoặc AO thấp hơn mức ADC đo được (khoảng 0,35 V).
  float docKhi() {
    float v[16];
    int soKhong = 0;
    for (float &x : v) {
      if (analogRead(CHAN_MQ2) == 0) soKhong++;
      x = analogReadMilliVolts(CHAN_MQ2) / 1000.0f / TI_LE_MQ2;
      delayMicroseconds(200);
    }
    return loiKeoDai(soKhong > 8, demKhi_) ? NAN : trungVi(v, 16);
  }

  // Trung vị 10 xung. Mỗi xung: bật LED, chờ 0,28 ms, đọc ADC, tắt LED ở 0,32 ms, chu kỳ 10 ms.
  float docKhoi() {
    float v[10];
    int n = 0;
    TickType_t moc = xTaskGetTickCount();
    for (int i = 0; i < 10; i++) {
      uint32_t t0 = micros();
      digitalWrite(CHAN_KHOI_LED, HIGH);
      while (micros() - t0 < 280) {}
      uint32_t t1 = micros();
      uint32_t mv = analogReadMilliVolts(CHAN_KHOI);
      while (micros() - t0 < 320) {}
      digitalWrite(CHAN_KHOI_LED, LOW);
      xungUs_ = micros() - t0;
      if (t1 - t0 < 300) v[n++] = mv / 1000.0f / TI_LE_KHOI;  // bỏ xung bị ngắt chen làm lệch giờ
      vTaskDelayUntil(&moc, pdMS_TO_TICKS(10));
    }
    float kq = n >= 5 ? trungVi(v, n) : NAN;
    // Đứt dây: chân đọc bị điện trở 15k kéo về 0, ADC cho giá trị ở đáy thang đo
    return loiKeoDai(isnan(kq) || kq * TI_LE_KHOI < 0.17f, demKhoi_) ? NAN : kq;
  }

  // Chỉ kết luận cảm biến lỗi khi bất thường 5 chu kỳ liên tiếp
  static bool loiKeoDai(bool batThuong, uint8_t &dem) {
    if (!batThuong) { dem = 0; return false; }
    if (dem < 5) dem++;
    return dem >= 5;
  }

  OneWire day_{CHAN_DS18B20};
  DallasTemperature ds_{&day_};
  DeviceAddress diaChi_{};
  bool coDs_ = false, daRaLenh_ = false;
  uint32_t tTim_ = 0, xungUs_ = 0;
  float nhietCuoi_ = NAN;
  uint8_t demLoi_ = 0, demKhi_ = 0, demKhoi_ = 0;
};
