// GuiTin.h - Gửi một tin có quét kênh, chờ ACK và phát lại (mục 2.6.3)
#pragma once
#include "CauHinh.h"
#include "GiaoThuc.h"

enum KetQuaGui : uint8_t { GUI_DUOC, GUI_THAT_BAI, GUI_BI_NGAT };

template <class Song>
class GuiTin {
 public:
  explicit GuiTin(Song &s) : song_(s) {}
  void datSoThuTu(uint16_t n) { soThuTu_ = n; }
  uint16_t soThuTu() const { return soThuTu_; }

  // Mỗi tin mới có một số thứ tự mới; các lần phát lại giữ nguyên số đó.
  // ngat() được hỏi trước mỗi lần phát lại: nếu có cảnh báo cao hơn thì bỏ tin cũ.
  template <class Ngat>
  KetQuaGui gui(GoiTin g, uint8_t soLan, Ngat ngat) {
    g.soThuTu = ++soThuTu_;
    g.nguon = MA_NUT;
    g.dich = MA_GATEWAY;
    g.rssiAck = rssiAck;
    uint8_t b[DAI_GOI];
    dongGoi(g, b);
    for (uint8_t lan = 1; lan <= soLan; lan++) {
      if (lan > 1) {
        song_.cho(song_.ngauNhien(50, 250));
        if (ngat()) return GUI_BI_NGAT;
      }
      for (int i = 0; i < 10 && song_.kenhBan(); i++) song_.cho(song_.ngauNhien(30, 150));
      soLanPhat++;
      if (!song_.phat(b, DAI_GOI)) continue;
      song_.batThu();
      if (choAck(g.soThuTu)) { song_.nghi(); return GUI_DUOC; }
    }
    song_.nghi();
    return GUI_THAT_BAI;
  }

  uint32_t soLanPhat = 0;                 // tổng số lần phát, kể cả phát lại
  int8_t rssiAck = 0;
  uint8_t trangThaiGateway = 0;

 private:
  bool choAck(uint16_t so) {
    uint32_t t = song_.ms(), qua;
    uint8_t b[DAI_GOI];
    GoiAck a;
    while ((qua = song_.ms() - t) < CHO_ACK_MS) {
      size_t n = song_.thu(b, sizeof b, CHO_ACK_MS - qua);
      if (n && giaiMaAck(b, n, a) && a.nguon == MA_GATEWAY && a.dich == MA_NUT && a.soThuTu == so) {
        rssiAck = (int8_t)(song_.rssi < -127 ? -127 : song_.rssi);
        trangThaiGateway = a.trangThai;
        return true;
      }
    }
    return false;
  }
  Song &song_;
  uint16_t soThuTu_ = 0;
};
