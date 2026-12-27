// HangTin.h - Hàng đợi 20 tin Telegram; khi đầy thì bỏ tin có mức thấp nhất (mục 2.8.5)
#pragma once
#include "QuanLy.h"

constexpr int DAI_HANG = 20;

class HangTin {
 public:
  static uint8_t uuTien(const SuKien &s) {
    if (s.loai == SK_BAO_DONG) return s.tin.muc;             // 2 hoặc 3
    if (s.loai == SK_MAT_DIEN || s.loai == SK_MAT_KET_NOI) return 1;
    return 0;                                                // tin báo đã hết sự cố
  }
  void them(const SuKien &s) {
    if (n_ == DAI_HANG) {
      int thap = 0;                                          // tin mức thấp nhất, cũ nhất
      for (int i = 1; i < n_; i++) if (uuTien(a_[i]) < uuTien(a_[thap])) thap = i;
      if (uuTien(a_[thap]) > uuTien(s)) return;
      xoa(thap);
    }
    a_[n_] = s;
    id_[n_++] = ++id;
  }
  // Xem tin đầu hàng mà chưa lấy ra; chỉ xóa sau khi gửi thành công
  bool xem(SuKien &s, uint32_t &ma) const {
    if (n_ == 0) return false;
    s = a_[0];
    ma = id_[0];
    return true;
  }
  void xong(uint32_t ma) {                                   // tin có thể đã bị đẩy ra trong lúc gửi
    for (int i = 0; i < n_; i++) if (id_[i] == ma) { xoa(i); return; }
  }
  int soTin() const { return n_; }

 private:
  void xoa(int k) {
    for (int i = k + 1; i < n_; i++) { a_[i - 1] = a_[i]; id_[i - 1] = id_[i]; }
    n_--;
  }
  SuKien a_[DAI_HANG];
  uint32_t id_[DAI_HANG], id = 0;
  int n_ = 0;
};

// Gửi thất bại: thử lại sau 5 s, tăng dần tới 60 s
inline uint32_t choGuiLai(uint32_t truoc) { return truoc == 0 ? 5000 : (truoc * 2 > 60000 ? 60000 : truoc * 2); }
