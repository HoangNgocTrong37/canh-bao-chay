// BaoDong.h - Nhịp còi, nhịp LED, tắt tiếng tạm thời và phát hiện mất điện lưới
// Tệp này phải GIỐNG HỆT nhau trong hai thư mục NutPhong và Gateway.
#pragma once
#include <stdint.h>

constexpr uint32_t TAT_COI_MS = 120000;   // nhấn nút chỉ tắt tiếng 2 phút

class BoCoi {
 public:
  // Gọi mỗi khi có mức mới. Mức tăng thì hủy tắt tiếng để còi kêu lại ngay.
  void datMuc(uint8_t muc) {
    if (muc > muc_) dangTat_ = false;
    muc_ = muc;
  }
  void huyTat() { dangTat_ = false; }
  void tatTieng(uint32_t now) {
    if (muc_ < 2) return;
    dangTat_ = true;
    tTat_ = now;
  }
  bool dangTat(uint32_t now) {
    if (dangTat_ && (now - tTat_ >= TAT_COI_MS || muc_ < 2)) dangTat_ = false;
    return dangTat_;
  }
  // Ba tiếng bíp ngắn, dùng khi một phòng mất kết nối
  void bipNgan(uint32_t now) { bip_ = true; tBip_ = now; }
  // Mức chân còi tại thời điểm now
  bool keu(uint32_t now) {
    if (muc_ >= 2 && !dangTat(now)) return muc_ == 3 || (now / 500) % 2 == 0;
    if (bip_) {
      uint32_t d = now - tBip_;
      if (d < 900) return (d / 150) % 2 == 0;
      bip_ = false;
    }
    return false;
  }

 private:
  uint8_t muc_ = 0;
  bool dangTat_ = false, bip_ = false;
  uint32_t tTat_ = 0, tBip_ = 0;
};

// LED đỏ theo mức cảnh báo (Bảng 2.9)
inline bool ledDo(uint8_t muc, uint32_t now) {
  switch (muc) {
    case 0: return false;
    case 1: return (now / 1000) % 2 == 0;   // nháy chậm
    case 2: return (now / 200) % 2 == 0;    // nháy nhanh
    default: return true;
  }
}

// Kết luận mất điện khi điện áp tại chân đo dưới 1,5 V liên tục 0,5 s
class DoNguonLuoi {
 public:
  bool capNhat(float vChan, uint32_t now) {
    bool thay = matDien_ ? (vChan > 2.0f) : (vChan < 1.5f);
    if (!thay) dem_ = false;
    else if (!dem_) { dem_ = true; t_ = now; }
    else if (now - t_ >= 500) { matDien_ = !matDien_; dem_ = false; }
    return matDien_;
  }
  bool matDien() const { return matDien_; }

 private:
  bool matDien_ = false, dem_ = false;
  uint32_t t_ = 0;
};
