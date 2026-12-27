// CauHinh.h - Các giá trị cấu hình của Gateway
// Wi-Fi, token Telegram và mật khẩu KHÔNG ghi ở đây mà nhập qua Serial Monitor
// (lệnh wifi, token, chat, ap) để lưu vào bộ nhớ NVS.
#pragma once
#include <stdint.h>

// ===== Chân ESP32 (Bảng 2.5). Chân LoRa nằm trong SongLoRa.h =====
constexpr int CHAN_SDA = 21;
constexpr int CHAN_SCL = 22;
constexpr int CHAN_COI = 27;              // mức cao = còi kêu (còi kích mức thấp, nối qua S8050)
constexpr int CHAN_NUT_TAT = 32;          // nút Tắt còi
constexpr int CHAN_NUT_MENU = 33;         // nút Thử / Menu
constexpr int CHAN_LED_DO = 14;
constexpr int CHAN_LED_XANH = 13;
constexpr int CHAN_NGUON = 39;            // 5 V trước UPS qua phân áp 10k/15k
constexpr int CHAN_CAM_TX = 25;           // UART2 chờ sẵn cho ESP32-CAM, chưa dùng
constexpr int CHAN_CAM_RX = 26;

// ===== Phòng =====
constexpr int SO_PHONG = 2;               // mã nút là 1..SO_PHONG
constexpr uint32_t MAT_KET_NOI_MS = 95000;

// ===== Thời gian =====
constexpr const char *MUI_GIO = "ICT-7";
constexpr const char *MAY_CHU_GIO_1 = "pool.ntp.org";
constexpr const char *MAY_CHU_GIO_2 = "time.google.com";

// ===== Nhật ký CSV trong flash: hai tệp luân phiên, mỗi tệp tối đa =====
constexpr uint32_t DAI_NHAT_KY = 500000;  // byte, khoảng 6 000-7 000 dòng
