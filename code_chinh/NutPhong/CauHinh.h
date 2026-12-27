// CauHinh.h - Các giá trị cần sửa của nút phòng
#pragma once
#include <stdint.h>

// ===== PHẢI SỬA TRƯỚC KHI NẠP =====
constexpr uint8_t MA_NUT = 1;             // Phòng 1: để 1. Phòng 2: đổi thành 2 rồi mới nạp.

// ===== Chân ESP32 (Bảng 2.4). Chân LoRa nằm trong SongLoRa.h =====
constexpr int CHAN_MQ2 = 34;              // AO qua phân áp 15k/10k
constexpr int CHAN_KHOI = 33;             // Vo của GP2Y1010 qua phân áp 10k/15k
constexpr int CHAN_KHOI_LED = 32;         // qua S8050, mức cao = LED sáng
constexpr int CHAN_DS18B20 = 4;
constexpr int CHAN_COI = 27;              // mức cao = còi kêu (còi kích mức thấp, nối qua S8050)
constexpr int CHAN_TAI = 25;              // module MOSFET hoặc S8050, mức cao = tải chạy
constexpr int CHAN_NUT = 26;              // nút nhấn nối GND
constexpr int CHAN_LED_DO = 14;
constexpr int CHAN_LED_XANH = 13;
constexpr int CHAN_NGUON = 39;            // 5 V trước UPS qua phân áp 10k/15k

// ===== Hiệu chuẩn =====
constexpr float TI_LE_MQ2 = 0.4f;         // 10 / (15 + 10)
constexpr float TI_LE_KHOI = 0.6f;        // 15 / (10 + 15)
constexpr float BU_NHIET = 0.0f;          // °C, cộng vào số đọc DS18B20 sau mục 3.3.1

// ===== Tầng 1: luật ngưỡng an toàn (Bảng 2.10) =====
constexpr float T_NGUY_HIEM = 57.0f;      // °C, 2 lần đo liên tiếp
constexpr float V_KHI_NGUY_HIEM = 4.0f;   // V tại chân AO, 3 s
constexpr float V_KHOI_NGUY_HIEM = 1.5f;  // V so với nền, 4 s
constexpr uint32_t SAY_MQ2_MS = 300000;   // MQ-2 cần sấy 5 phút sau khi bật nguồn

// ===== Tầng 2: điểm gãy hàm liên thuộc (Bảng 2.11), sửa theo Bảng 3.4 sau hiệu chuẩn =====
constexpr float DIEM_X1[3] = {0.5f, 2.0f, 5.0f};    // tốc độ tăng nhiệt, °C/phút
constexpr float DIEM_X2[3] = {10.0f, 30.0f, 60.0f}; // khí tăng, % so với nền
constexpr float DIEM_X3[3] = {0.1f, 0.3f, 0.7f};    // khói tăng, V so với nền

// ===== Mức cảnh báo (Bảng 2.9, mục 2.7.6) =====
constexpr float NGUONG_Z[4] = {0, 22, 50, 75};      // z bắt đầu mức 1, 2, 3
constexpr float TRE_Z = 5;                // phải thấp hơn ngưỡng 5 đơn vị mới hạ mức
constexpr uint8_t XAC_NHAN_LEN = 3;       // số chu kỳ 1 s để tăng mức
constexpr uint8_t XAC_NHAN_XUONG = 30;    // số chu kỳ 1 s để giảm mức

// ===== Giá trị nền =====
constexpr float TAU_NEN = 1800.0f;        // s, hằng số thời gian 30 phút
constexpr float LECH_KHI = 0.30f;         // nền khí lệch quá 30 % thì báo lỗi hiệu chuẩn
constexpr float LECH_KHOI = 0.30f;        // nền khói lệch quá 0,3 V thì báo lỗi hiệu chuẩn

// ===== LoRa (mục 2.6.3, 2.6.4) =====
constexpr uint32_t NHIP_TIM_MS = 30000;   // cộng thêm 0-2 s ngẫu nhiên
constexpr uint32_t GUI_LAI_BAO_DONG_MS = 10000;
constexpr uint8_t SO_LAN_PHAT = 5;
constexpr uint32_t CHO_ACK_MS = 400;
