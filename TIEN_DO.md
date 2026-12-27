# Tiến độ

Agent cập nhật tệp này sau mỗi bước. Chỉ đánh dấu `[x]` khi đã có ảnh, dòng Serial hoặc số đo của người dùng.

**Cập nhật lần cuối:** 27/12/2026
**Đang ở:** Bước 0, chưa có bước nào được xác nhận trên mạch thật.

## Linh kiện

| Món | Cần | Có | Ghi chú |
| --- | --- | --- | --- |
| ESP32 30 chân + đế | 3 | 3 | Không có dự phòng |
| LoRa Ra-02 + ăng-ten | 3 | 3 | Đã xem ảnh mặt sau, đúng 8 chân cần dùng |
| MQ-2 | 2 | 2 | Một con đã thấy khắc MQ-2, con kia chưa xem |
| GP2Y1010AU0F | 2 | 2 | **Chưa có cáp 6 chân** |
| DS18B20 | 2 | 2 | |
| OLED 4 chân | 1 | 1 | |
| Còi kích mức thấp | 3 | 3 | |
| Đầu báo khói độc lập | 2 | 2 | Chưa rõ có kèm pin không |
| Pin 18650 có mạch bảo vệ | 3 | 3 | Chưa đo điện áp |
| Adapter 5 V 1 A | 3 | 3 | Một cái đã xem nhãn, hai cái chưa |
| Breadboard, dây Dupont, công tắc | đủ | đủ | Hai breadboard còn linh kiện cũ, phải rút ra |
| LED, nút nhấn, tụ 220 và 470 µF | đủ | đủ | |
| Điện trở | đủ | ? | Đang lẫn trong một túi, phải đo và phân loại |
| Transistor S8050 | 5–7 | ? | Thấy ít nhất 4, cần đếm lại |
| Tụ 100 µF, tụ gốm 104 | 3 + 3 | ? | Chưa xác nhận |
| **UPS 5 V dùng 1 pin** | 3 | 0 | Chưa mua |
| **Mô-đun MOSFET D4184** | 2 | 0 | Có thể thay bằng S8050 |
| **Cáp JST ZH 1.5 mm 6 chân** | 2 | 0 | Chưa mua |
| **Jack DC cái 5.5 × 2.1 loại vít** | 3 | 0 | Chưa mua |
| Quạt hoặc đèn 5 V | 2 | ? | Chưa xác nhận |
| Đồng hồ vạn năng | 1 | ? | Bắt buộc phải có |

## Các bước

Số bước theo [`huong_dan/5_kich_ban_chi_tiet.md`](huong_dan/5_kich_ban_chi_tiet.md). Ô "–" nghĩa là không áp dụng.

| Bước | Nội dung | Phòng 1 | Phòng 2 | Gateway |
| --- | --- | --- | --- | --- |
| 0 | Chuẩn bị, phân loại, cài phần mềm | [ ] | [ ] | [ ] |
| 1 | LED, nút nhấn | [ ] | [ ] | [ ] |
| 2 | DS18B20 | [ ] | [ ] | – |
| 3 | MQ-2 | [ ] | [ ] | – |
| 4 | Còi | [ ] | [ ] | [ ] |
| 5 | LoRa: đọc mã chip | [ ] | [ ] | [ ] |
| 6 | LoRa: gửi và nhận | [ ] | [ ] | [ ] |
| 7 | GP2Y1010 | [ ] | [ ] | – |
| 8 | Tải 5 V | [ ] | [ ] | – |
| 9 | OLED | – | – | [ ] |
| 10 | Khóa các chân đọc trước khi nạp mã chính | [ ] | [ ] | [ ] |
| 11 | Nạp mã chính, thử từng bộ | [ ] | [ ] | [ ] |
| 12 | Ghép nút phòng với Gateway | [ ] | [ ] | [ ] |
| 13 | Wi-Fi, web, Telegram | – | – | [ ] |
| 14 | UPS, pin, báo mất điện | [ ] | [ ] | [ ] |
| 15 | Hàn mạch, lắp hộp | [ ] | [ ] | [ ] |
| 16 | Hiệu chuẩn, chốt ngưỡng | [ ] | [ ] | – |
| 17 | Đo đạc cho Chương 3 | [ ] | [ ] | [ ] |
| 18 | Cập nhật báo cáo | [ ] | | |

Thứ tự làm: phòng 1 bước 0–5 → Gateway bước 1, 4, 5, 9 → bước 6 cho hai bộ → phòng 1 bước 7, 8 → bước 10–13 → phòng 2 làm lại từ đầu → bước 14–18.

## Số đo đã ghi

Ghi số thật kèm ngày. Không ghi số ước lượng.

| Ngày | Bộ | Đại lượng | Giá trị | Cách đo |
| --- | --- | --- | --- | --- |
| | | | | |

## Quyết định đã chốt

| Ngày | Nội dung |
| --- | --- |
| 26/12/2026 | Dùng ESP32 30 chân, giữ nguyên số GPIO |
| 26/12/2026 | Còi kích mức thấp nối qua S8050, không đổi mã |
| 26/12/2026 | Dùng điện trở 1,2 kΩ thay 1 kΩ |

## Còn chờ người dùng quyết định

- Dùng S8050 thay hẳn mô-đun MOSFET, hay chờ mua MOSFET?
- Mua UPS mẫu nào?

## Vướng mắc

| Ngày | Hiện tượng | Đã thử | Kết quả |
| --- | --- | --- | --- |
| | | | |
