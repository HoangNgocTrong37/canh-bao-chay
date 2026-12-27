// QuanLy.h - Trạng thái các phòng, lọc gói trùng và phát hiện mất kết nối (mục 2.6.4)
// Không dùng hàm nào của Arduino, nên biên dịch và chạy thử được trên máy tính.
#pragma once
#include "CauHinh.h"
#include "GiaoThuc.h"

enum LoaiSuKien : uint8_t { SK_BAO_DONG, SK_HET_BAO_DONG, SK_MAT_KET_NOI, SK_CO_KET_NOI, SK_MAT_DIEN, SK_CO_DIEN };

struct SuKien {
  LoaiSuKien loai;
  uint8_t phong;                          // 1..SO_PHONG, 0 = chính Gateway
  uint32_t ms;                            // thời điểm xảy ra
  GoiTin tin;                             // số liệu lúc đó
};

struct Phong {
  bool coTin = false;                     // đã nhận ít nhất một gói từ khi Gateway khởi động
  bool matKetNoi = false;
  GoiTin tin;
  int rssi = 0;
  float snr = 0;
  uint32_t tNhan = 0;
  uint32_t soGoi = 0, soTrung = 0;        // số tin khác nhau và số gói trùng
  uint32_t doNhan = 0;                    // số gói đo GOI_DO nhận được
  uint16_t doDau = 0, doCuoi = 0;
  float tongRssi = 0, tongSnr = 0;
};

class QuanLy {
 public:
  Phong phong[SO_PHONG];

  // Xử lý một gói hợp lệ. Ghi các sự kiện mới vào sk (tối đa 4), trả về số sự kiện.
  int xuLy(const GoiTin &g, int rssi, float snr, uint32_t now, SuKien *sk, bool &trung) {
    trung = false;
    if (g.nguon < 1 || g.nguon > SO_PHONG) return 0;
    Phong &p = phong[g.nguon - 1];
    int n = 0;
    // Gói "khởi động" trùng số sau hơn 10 s là lần khởi động khác, không phải gói phát lại
    trung = p.coTin && g.soThuTu == p.tin.soThuTu && !(g.loai == GOI_KHOI_DONG && now - p.tNhan > 10000);
    const bool vuaCoLai = p.matKetNoi;
    p.matKetNoi = false;
    p.tNhan = now;
    p.rssi = rssi;
    p.snr = snr;
    if (vuaCoLai) sk[n++] = {SK_CO_KET_NOI, g.nguon, now, g};
    if (trung) { p.soTrung++; return n; }

    const uint8_t mucCu = p.coTin ? p.tin.muc : 0;
    const bool dienCu = p.coTin && (p.tin.co & CO_MAT_DIEN);
    p.coTin = true;
    p.tin = g;
    p.soGoi++;
    if (g.loai == GOI_DO) {
      if (p.doNhan == 0) p.doDau = g.soThuTu;
      p.doCuoi = g.soThuTu;
      p.doNhan++;
      p.tongRssi += rssi;
      p.tongSnr += snr;
    }
    if (g.muc > mucCu && g.muc >= 2) sk[n++] = {SK_BAO_DONG, g.nguon, now, g};
    if (g.muc < 2 && mucCu >= 2) sk[n++] = {SK_HET_BAO_DONG, g.nguon, now, g};
    const bool dien = g.co & CO_MAT_DIEN;
    if (dien != dienCu) sk[n++] = {dien ? SK_MAT_DIEN : SK_CO_DIEN, g.nguon, now, g};
    return n;
  }

  // Gọi định kỳ. Phòng mất kết nối vẫn giữ mức cảnh báo cuối cùng, không tự xóa.
  int kiemTra(uint32_t now, SuKien *sk) {
    int n = 0;
    for (int i = 0; i < SO_PHONG; i++) {
      Phong &p = phong[i];
      if (!p.matKetNoi && now - p.tNhan > MAT_KET_NOI_MS) {
        p.matKetNoi = true;
        sk[n++] = {SK_MAT_KET_NOI, (uint8_t)(i + 1), now, p.tin};
      }
    }
    return n;
  }

  uint8_t mucCaoNhat() const {
    uint8_t m = 0;
    for (const Phong &p : phong) if (p.coTin && p.tin.muc > m) m = p.tin.muc;
    return m;
  }
  bool coMatKetNoi() const {
    for (const Phong &p : phong) if (p.matKetNoi) return true;
    return false;
  }
  void xoaThongKe() {
    for (Phong &p : phong) { p.doNhan = p.soGoi = p.soTrung = 0; p.tongRssi = p.tongSnr = 0; }
  }
};
