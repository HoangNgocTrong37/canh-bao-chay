// GiaoThuc.h - Khung gói tin LoRa (Chương 2, mục 2.6.2)
// Tệp này phải GIỐNG HỆT nhau trong hai thư mục NutPhong và Gateway.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

constexpr uint8_t PHIEN_BAN_GIAO_THUC = 1;
constexpr uint8_t MA_MANG = 0xA7;       // đổi số này nếu gần đó có hệ thống giống vậy
constexpr uint8_t MA_GATEWAY = 0x00;
constexpr size_t DAI_GOI = 20;
constexpr size_t DAI_ACK = 8;

enum LoaiGoi : uint8_t {
  GOI_KHOI_DONG = 1,
  GOI_NHIP_TIM = 2,
  GOI_CANH_BAO = 3,
  GOI_DO = 4,                           // chỉ dùng khi đo chất lượng LoRa (mục 3.6.2)
  GOI_ACK = 0x80
};

// Cờ trạng thái của nút phòng (1 byte)
constexpr uint8_t CO_MAT_DIEN = 0x01;
constexpr uint8_t CO_DANG_SAY = 0x02;   // MQ-2 chưa sấy đủ
constexpr uint8_t CO_TAT_COI = 0x04;
constexpr uint8_t CO_LOI_NHIET = 0x08;
constexpr uint8_t CO_LOI_KHI = 0x10;
constexpr uint8_t CO_LOI_KHOI = 0x20;
constexpr uint8_t CO_LECH_NEN = 0x40;   // nền mới lệch nhiều so với nền đã lưu
constexpr uint8_t CO_TANG_1 = 0x80;     // luật ngưỡng an toàn đang kích

// Cờ trạng thái của Gateway, nằm trong gói ACK
constexpr uint8_t GW_COI_KEU = 0x01;
constexpr uint8_t GW_TAT_COI = 0x02;
constexpr uint8_t GW_MAT_DIEN = 0x04;
constexpr uint8_t GW_CO_WIFI = 0x08;

struct GoiTin {
  uint8_t nguon = 0, dich = 0, loai = 0;
  uint16_t soThuTu = 0;
  uint8_t muc = 0, co = 0;
  float nhietDo = NAN;                  // °C, NAN nếu cảm biến lỗi
  float tocDo = 0;                      // °C/phút
  uint16_t khi = 0;                     // % so với nền
  uint16_t khoi = 0;                    // mV so với nền
  uint8_t ruiRo = 0;                    // 0-100
  int8_t rssiAck = 0;                   // dBm, 0 = chưa có
};

struct GoiAck {
  uint8_t nguon = 0, dich = 0;
  uint16_t soThuTu = 0;
  uint8_t trangThai = 0;
};

// CRC-16/CCITT-FALSE: đa thức 0x1021, giá trị đầu 0xFFFF
inline uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= (uint16_t)(*d++) << 8;
    for (int i = 0; i < 8; i++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}

inline long lamTronKep(float v, long nho, long lon) {
  long r = lroundf(v);
  return r < nho ? nho : (r > lon ? lon : r);
}
inline void ghi16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }   // byte thấp trước
inline uint16_t doc16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

inline void dongGoi(const GoiTin &g, uint8_t b[DAI_GOI]) {
  b[0] = PHIEN_BAN_GIAO_THUC;
  b[1] = MA_MANG;
  b[2] = g.nguon;
  b[3] = g.dich;
  b[4] = g.loai;
  ghi16(b + 5, g.soThuTu);
  b[7] = g.muc;
  b[8] = g.co;
  int16_t t = isnan(g.nhietDo) ? INT16_MIN : (int16_t)lamTronKep(g.nhietDo * 100, -32767, 32767);
  ghi16(b + 9, (uint16_t)t);
  b[11] = (uint8_t)(int8_t)lamTronKep(g.tocDo * 10, -127, 127);
  ghi16(b + 12, g.khi);
  ghi16(b + 14, g.khoi);
  b[16] = g.ruiRo;
  b[17] = (uint8_t)g.rssiAck;
  ghi16(b + 18, crc16(b, 18));
}

inline bool giaiMa(const uint8_t *b, size_t n, GoiTin &g) {
  if (n != DAI_GOI || b[0] != PHIEN_BAN_GIAO_THUC || b[1] != MA_MANG) return false;
  if (doc16(b + 18) != crc16(b, 18)) return false;
  if (b[4] < GOI_KHOI_DONG || b[4] > GOI_DO || b[7] > 3) return false;
  g.nguon = b[2];
  g.dich = b[3];
  g.loai = b[4];
  g.soThuTu = doc16(b + 5);
  g.muc = b[7];
  g.co = b[8];
  int16_t t = (int16_t)doc16(b + 9);
  g.nhietDo = (t == INT16_MIN) ? NAN : t / 100.0f;
  g.tocDo = (int8_t)b[11] / 10.0f;
  g.khi = doc16(b + 12);
  g.khoi = doc16(b + 14);
  g.ruiRo = b[16];
  g.rssiAck = (int8_t)b[17];
  return true;
}

inline void dongGoiAck(const GoiAck &a, uint8_t b[DAI_ACK]) {
  b[0] = PHIEN_BAN_GIAO_THUC;
  b[1] = MA_MANG;
  b[2] = a.nguon;
  b[3] = a.dich;
  b[4] = GOI_ACK;
  ghi16(b + 5, a.soThuTu);
  b[7] = a.trangThai;
}

inline bool giaiMaAck(const uint8_t *b, size_t n, GoiAck &a) {
  if (n != DAI_ACK || b[0] != PHIEN_BAN_GIAO_THUC || b[1] != MA_MANG || b[4] != GOI_ACK) return false;
  a.nguon = b[2];
  a.dich = b[3];
  a.soThuTu = doc16(b + 5);
  a.trangThai = b[7];
  return true;
}
