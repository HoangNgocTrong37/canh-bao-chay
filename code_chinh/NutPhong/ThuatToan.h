// ThuatToan.h - Thuật toán cảnh báo hai tầng (Chương 2, mục 2.7)
// Không dùng hàm nào của Arduino, nên biên dịch và chạy thử được trên máy tính.
#pragma once
#include <math.h>
#include <stdint.h>
#include <algorithm>
#include "CauHinh.h"

// ---------------------------------------------------------------- Tầng 2: Mamdani
// 27 luật ở Bảng 2.12: LUAT[nhiệt][khí][khói]; 0 An toàn, 1 Theo dõi, 2 Cảnh báo, 3 Nguy hiểm
constexpr uint8_t LUAT[3][3][3] = {
    {{0, 1, 1}, {1, 2, 2}, {1, 2, 3}},    // nhiệt Thấp
    {{1, 2, 2}, {2, 2, 3}, {2, 3, 3}},    // nhiệt Vừa
    {{1, 2, 3}, {2, 3, 3}, {3, 3, 3}}};   // nhiệt Cao
constexpr float TAP_RA[4][3] = {{0, 0, 30}, {15, 35, 55}, {45, 62, 80}, {70, 100, 100}};

inline float kep01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

inline void moHoa(float x, const float d[3], float m[3]) {
  float vua = kep01((x - d[0]) / (d[1] - d[0]));
  float cao = kep01((x - d[1]) / (d[2] - d[1]));
  m[0] = 1 - vua;
  m[1] = std::min(vua, 1 - cao);
  m[2] = cao;
}

inline float tamGiac(float z, const float t[3]) {
  float trai = t[0] == t[1] ? 1 : (z - t[0]) / (t[1] - t[0]);
  float phai = t[1] == t[2] ? 1 : (t[2] - z) / (t[2] - t[1]);
  return kep01(std::min(trai, phai));
}

// Trả về mức rủi ro z từ 0 đến 100
inline float suyLuanMo(float x1, float x2, float x3) {
  float a[3], b[3], c[3], kich[4] = {0, 0, 0, 0};
  moHoa(x1, DIEM_X1, a);
  moHoa(x2, DIEM_X2, b);
  moHoa(x3, DIEM_X3, c);
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      for (int k = 0; k < 3; k++) {
        float w = std::min(a[i], std::min(b[j], c[k]));      // phép VÀ
        uint8_t r = LUAT[i][j][k];
        kich[r] = std::max(kich[r], w);                      // tổng hợp
      }
  float tu = 0, mau = 0;
  for (int i = 0; i <= 1000; i++) {                          // giải mờ trọng tâm, bước 0,1
    float z = i * 0.1f, g = 0;
    for (int r = 0; r < 4; r++)
      if (kich[r] > 0) g = std::max(g, std::min(kich[r], tamGiac(z, TAP_RA[r])));
    tu += g * z;
    mau += g;
  }
  return mau > 0 ? tu / mau : 0;
}

inline uint8_t mucTheoZ(float z) {
  return z >= NGUONG_Z[3] ? 3 : z >= NGUONG_Z[2] ? 2 : z >= NGUONG_Z[1] ? 1 : 0;
}

inline float trungVi(float *v, int n) {
  std::sort(v, v + n);
  return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}

// ---------------------------------------------------------------- Đánh giá mỗi giây
struct MauDo {
  uint32_t ms = 0;                        // thời điểm lấy mẫu
  float nhietDo = NAN;                    // NAN nếu cảm biến lỗi
  float vKhi = NAN;                       // V tại chân AO của MQ-2
  float vKhoi = NAN;                      // V tại chân Vo của GP2Y1010
};

struct KetQua {
  uint8_t muc = 0;
  bool tangMuc = false;                   // vừa tăng mức ở chu kỳ này
  bool doTang1 = false;                   // lần tăng mức này do luật ngưỡng an toàn
  bool tang1 = false;                     // luật ngưỡng an toàn đang thỏa
  bool choXacNhan = false;                // mức 3, đã hết nguy hiểm, chờ người nhấn nút
  uint32_t t0 = 0;                        // lúc điều kiện báo động bắt đầu thỏa
  float x1 = 0, x2 = 0, x3 = 0, z = 0;
};

class DanhGia {
 public:
  float nenKhi = 0, nenKhoi = 0;          // V, 0 = chưa có
  bool lechNen = false;

  // Nền đã lưu trong bộ nhớ flash của lần chạy trước (0 nếu chưa có)
  void datNenLuu(float khi, float khoi) { luuKhi_ = khi; luuKhoi_ = khoi; }

  // Lấy lại nền từ đầu, bỏ qua giá trị đã lưu
  void layLaiNen() {
    nenKhi = nenKhoi = luuKhi_ = luuKhoi_ = 0;
    nKhi_ = nKhoi_ = 0;
    lechNen = false;
    demKhop_ = 0;
  }

  // Tín hiệu giả để thử chức năng; tín hiệu thật vẫn được xét song song
  void datGia(float x1, float x2, float x3, uint16_t giay) {
    g1_ = x1; g2_ = x2; g3_ = x3; conGia_ = giay;
  }
  bool dangGia() const { return conGia_ > 0; }

  // Người dùng nhấn nút. Trả về true nếu đã thoát mức 3.
  bool xacNhan() {
    if (!(kq_.muc == 3 && kq_.choXacNhan)) return false;
    kq_.muc = mucTheoZ(kq_.z);
    kq_.choXacNhan = false;
    demXuong_ = 0;
    return true;
  }

  const KetQua &capNhat(const MauDo &m, bool daSay) {
    const bool okT = !isnan(m.nhietDo), okG = !isnan(m.vKhi) && daSay, okS = !isnan(m.vKhoi);
    capNhatNenBanDau(m, okG, okS);

    // Ba đại lượng đầu vào; giá trị âm đưa về 0, cảm biến lỗi coi như 0
    kq_.x1 = okT ? tocDoNhiet(m.nhietDo) : xoaNhiet();
    kq_.x2 = (okG && nenKhi > 0) ? std::max(0.0f, (m.vKhi - nenKhi) / nenKhi * 100) : 0;
    kq_.x3 = (okS && nenKhoi > 0) ? std::max(0.0f, m.vKhoi - nenKhoi) : 0;
    const bool gia = conGia_ > 0;
    if (gia) {
      conGia_--;
      kq_.x1 = std::max(kq_.x1, g1_);
      kq_.x2 = std::max(kq_.x2, g2_);
      kq_.x3 = std::max(kq_.x3, g3_);
    }

    // Tầng 1
    dem1(0, okT && m.nhietDo >= T_NGUY_HIEM, m.ms);
    dem1(1, okG && m.vKhi >= V_KHI_NGUY_HIEM, m.ms);
    dem1(2, kq_.x3 >= V_KHOI_NGUY_HIEM, m.ms);
    static constexpr uint8_t CAN[3] = {2, 3, 4};
    kq_.tang1 = false;
    bool conDieuKien = false;
    uint32_t t0Tang1 = m.ms;
    for (int i = 0; i < 3; i++) {
      conDieuKien |= n1_[i] > 0;
      if (n1_[i] >= CAN[i]) {
        kq_.tang1 = true;
        if (m.ms - t1_[i] > m.ms - t0Tang1) t0Tang1 = t1_[i];
      }
    }

    // Tầng 2
    kq_.z = suyLuanMo(kq_.x1, kq_.x2, kq_.x3);
    const uint8_t mz = mucTheoZ(kq_.z);
    uint8_t len = 0;
    for (int i = 1; i <= 3; i++) {
      if (mz >= i) {
        if (n2_[i] == 0) t2_[i] = m.ms;
        if (n2_[i] < 255) n2_[i]++;
        if (n2_[i] >= XAC_NHAN_LEN) len = i;
      } else n2_[i] = 0;
    }

    // Lấy mức cao hơn của hai tầng
    const uint8_t moi = kq_.tang1 ? 3 : len;
    kq_.tangMuc = moi > kq_.muc;
    if (kq_.tangMuc) {
      kq_.doTang1 = kq_.tang1 && len < 3;
      kq_.t0 = kq_.doTang1 ? t0Tang1 : t2_[moi];
      kq_.muc = moi;
      demXuong_ = 0;
      kq_.choXacNhan = false;
    } else if (kq_.muc > 0) {
      bool thap = !conDieuKien && kq_.z < NGUONG_Z[kq_.muc] - TRE_Z;
      demXuong_ = thap ? std::min<int>(demXuong_ + 1, 255) : 0;
      bool du = demXuong_ >= XAC_NHAN_XUONG;
      if (kq_.muc == 3) kq_.choXacNhan = du;                 // mức 3 chỉ thoát khi có người xác nhận
      else if (du) { kq_.muc = mz; demXuong_ = 0; }
    }

    // Nền chỉ trôi theo tín hiệu khi đang an toàn
    if (kq_.muc == 0 && mz == 0 && !gia) {
      if (okG && nenKhi > 0) nenKhi += (m.vKhi - nenKhi) / TAU_NEN;
      if (okS && nenKhoi > 0) nenKhoi += (m.vKhoi - nenKhoi) / TAU_NEN;
    }
    if (lechNen) {                                           // tín hiệu đã về gần nền trong 60 s
      bool khop = (!okG || nenKhi <= 0 || fabsf(m.vKhi - nenKhi) < nenKhi * LECH_KHI / 2) &&
                  (!okS || nenKhoi <= 0 || fabsf(m.vKhoi - nenKhoi) < LECH_KHOI / 2);
      demKhop_ = khop ? demKhop_ + 1 : 0;
      if (demKhop_ >= 60) { lechNen = false; demKhop_ = 0; }
    }
    return kq_;
  }

  const KetQua &ketQua() const { return kq_; }

 private:
  static constexpr int N_NEN = 10;        // số mẫu lấy trung vị để đặt nền ban đầu
  static constexpr int N_T = 61;

  // Tốc độ tăng nhiệt trong 60 s gần nhất, °C/phút
  float tocDoNhiet(float t) {
    if (nT_ < N_T) vT_[nT_++] = t;
    else {
      for (int i = 1; i < N_T; i++) vT_[i - 1] = vT_[i];
      vT_[N_T - 1] = t;
    }
    return std::max(0.0f, t - vT_[0]);
  }
  float xoaNhiet() { nT_ = 0; return 0; }

  void dem1(int i, bool dk, uint32_t ms) {
    if (!dk) { n1_[i] = 0; return; }
    if (n1_[i] == 0) t1_[i] = ms;
    if (n1_[i] < 255) n1_[i]++;
  }

  // Nền mới cao hơn hẳn nền đã lưu thì có thể phòng đang có khói: giữ nền cũ và báo lỗi.
  float chonNen(float moi, float luu, float lechChoPhep) {
    if (luu <= 0 || fabsf(moi - luu) <= lechChoPhep) return moi;
    lechNen = true;
    return std::min(moi, luu);
  }

  void capNhatNenBanDau(const MauDo &m, bool okG, bool okS) {
    if (okG && nenKhi <= 0) {
      vKhi_[nKhi_++] = m.vKhi;
      if (nKhi_ == N_NEN) { nenKhi = chonNen(trungVi(vKhi_, N_NEN), luuKhi_, luuKhi_ * LECH_KHI); nKhi_ = 0; }
    }
    if (okS && nenKhoi <= 0) {
      vKhoi_[nKhoi_++] = m.vKhoi;
      if (nKhoi_ == N_NEN) { nenKhoi = chonNen(trungVi(vKhoi_, N_NEN), luuKhoi_, LECH_KHOI); nKhoi_ = 0; }
    }
  }

  KetQua kq_;
  float luuKhi_ = 0, luuKhoi_ = 0;
  float vKhi_[N_NEN], vKhoi_[N_NEN], vT_[N_T];
  int nKhi_ = 0, nKhoi_ = 0, nT_ = 0, demXuong_ = 0, demKhop_ = 0;
  uint8_t n1_[3] = {0, 0, 0}, n2_[4] = {0, 0, 0, 0};
  uint32_t t1_[3] = {0, 0, 0}, t2_[4] = {0, 0, 0, 0};
  float g1_ = 0, g2_ = 0, g3_ = 0;
  uint16_t conGia_ = 0;
};
