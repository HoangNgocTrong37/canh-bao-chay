// ManHinh.h - Vẽ các trang trên OLED 128x64 bằng phông có dấu tiếng Việt (4 dòng x 16 ký tự)
#pragma once
#include <stdio.h>
#include "QuanLy.h"

constexpr int SO_TRANG = 4;               // tổng quan, Phòng 1, Phòng 2, mạng

struct ThongTinChung {
  bool matDien = false, coWifi = false, loraOk = true;
  char gio[12] = "";                      // hh:mm:ss, rỗng nếu chưa có giờ
  char tenAp[24] = "", matKhauAp[24] = "", ipSta[20] = "";
};

inline const char *tenMuc(uint8_t m) {
  static const char *T[4] = {"An toàn", "Theo dõi", "CẢNH BÁO", "NGUY HIỂM"};
  return T[m > 3 ? 3 : m];
}

inline void dong(u8g2_t *u, int i, const char *s, bool dao = false) {
  if (dao) { u8g2_SetDrawColor(u, 1); u8g2_DrawBox(u, 0, i * 16, 128, 16); u8g2_SetDrawColor(u, 0); }
  u8g2_DrawUTF8(u, 0, i * 16 + 14, s);
  u8g2_SetDrawColor(u, 1);
}

inline void veManHinh(u8g2_t *u, int trang, const QuanLy &q, const ThongTinChung &t, uint32_t now) {
  char s[48];
  u8g2_ClearBuffer(u);
  u8g2_SetFont(u, u8g2_font_unifont_t_vietnamese2);
  u8g2_SetDrawColor(u, 1);
  u8g2_SetFontMode(u, 1);

  if (q.mucCaoNhat() >= 2) {              // có báo động: luôn hiện phòng bị sự cố
    int d = 0;
    for (int i = 0; i < SO_PHONG && d < 4; i++) {
      const Phong &p = q.phong[i];
      if (!p.coTin || p.tin.muc < 2) continue;
      snprintf(s, sizeof s, "PHÒNG %d%s", i + 1, p.matKetNoi ? " (mất LL)" : "");
      dong(u, d++, s, true);
      snprintf(s, sizeof s, "%s z=%d", tenMuc(p.tin.muc), p.tin.ruiRo);
      dong(u, d++, s, p.tin.muc == 3);
    }
    if (d == 2) {
      for (int i = 0; i < SO_PHONG; i++) {
        const Phong &p = q.phong[i];
        if (!p.coTin || p.tin.muc < 2) continue;
        if (isnan(p.tin.nhietDo)) snprintf(s, sizeof s, "Nhiệt: lỗi");
        else snprintf(s, sizeof s, "Nhiệt %.1f°C", p.tin.nhietDo);
        dong(u, 2, s);
        snprintf(s, sizeof s, "K+%u%% B+%.2fV", p.tin.khi, p.tin.khoi / 1000.0);
        dong(u, 3, s);
      }
    }
  } else if (trang == 0) {
    for (int i = 0; i < 2; i++) {
      const Phong &p = q.phong[i];
      if (p.matKetNoi) snprintf(s, sizeof s, "P%d MẤT KẾT NỐI", i + 1);
      else if (!p.coTin) snprintf(s, sizeof s, "P%d đang chờ", i + 1);
      else if (isnan(p.tin.nhietDo)) snprintf(s, sizeof s, "P%d %s", i + 1, tenMuc(p.tin.muc));
      else snprintf(s, sizeof s, "P%d %s %.0f°", i + 1, tenMuc(p.tin.muc), p.tin.nhietDo);
      dong(u, i, s, p.matKetNoi);
    }
    dong(u, 2, !t.loraOk ? "LỖI LORA" : t.matDien ? "MẤT ĐIỆN LƯỚI" : "Điện lưới: có", !t.loraOk || t.matDien);
    snprintf(s, sizeof s, "%s %s", t.coWifi ? "WiFi: có" : "WiFi: ko", t.gio);
    dong(u, 3, s);
  } else if (trang <= SO_PHONG) {
    const Phong &p = q.phong[trang - 1];
    if (!p.coTin) {
      snprintf(s, sizeof s, "Phòng %d", trang);
      dong(u, 0, s);
      dong(u, 1, p.matKetNoi ? "Mất kết nối" : "Đang chờ tin");
    } else {
      snprintf(s, sizeof s, "P%d %s", trang, p.matKetNoi ? "MẤT KẾT NỐI" : tenMuc(p.tin.muc));
      dong(u, 0, s, p.matKetNoi);
      if (p.tin.co & CO_LOI_NHIET) snprintf(s, sizeof s, "LỖI CB NHIỆT");
      else snprintf(s, sizeof s, "%.1f° +%.1f°/ph", p.tin.nhietDo, p.tin.tocDo);
      dong(u, 1, s);
      if (p.tin.co & CO_LOI_KHI) snprintf(s, sizeof s, "LỖI CB KHÍ");
      else if (p.tin.co & CO_LOI_KHOI) snprintf(s, sizeof s, "LỖI CB KHÓI");
      else if (p.tin.co & CO_LECH_NEN) snprintf(s, sizeof s, "LỆCH NỀN");
      else if (p.tin.co & CO_DANG_SAY) snprintf(s, sizeof s, "Đang sấy MQ-2");
      else snprintf(s, sizeof s, "K+%u%% B+%.2fV", p.tin.khi, p.tin.khoi / 1000.0);
      dong(u, 2, s);
      snprintf(s, sizeof s, "%s %ddBm %lus", (p.tin.co & CO_MAT_DIEN) ? "PIN" : "Lưới", p.rssi, (unsigned long)((now - p.tNhan) / 1000));
      dong(u, 3, s);
    }
  } else {
    dong(u, 0, t.tenAp);
    snprintf(s, sizeof s, "MK:%s", t.matKhauAp);
    dong(u, 1, s);
    dong(u, 2, "192.168.4.1");
    dong(u, 3, t.coWifi ? t.ipSta : "WiFi: chưa nối");
  }
}
