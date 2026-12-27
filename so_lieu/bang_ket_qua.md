# Bảng kết quả đo

Chỉ điền số đo thật, kèm ngày đo. Ô chưa đo để trống. Không điền số ước tính hoặc số mô phỏng.

## Bảng 3.1. Kiểm tra từng khối

| Khối | Yêu cầu | Phòng 1 | Phòng 2 | Gateway |
| --- | --- | --- | --- | --- |
| Nguồn 5 V sau UPS | 4,9–5,1 V, có và không có adapter | | | |
| Nguồn 3,3 V | 3,2–3,4 V | | | |
| Chuyển nguồn | Gạt công tắc 10 lần, không khởi động lại | | | |
| Phát hiện mất điện | GPIO39: 3,0 V / gần 0 V | | | |
| LoRa | Thanh ghi 0x42 = 0x12 | | | |
| DS18B20 | CRC đúng | | | – |
| MQ-2 | GPIO34 ≤ 2,0 V | | | – |
| GP2Y1010 | Tăng khi đưa vật nhỏ vào, bỏ ra thì trở về | | | – |
| Còi | Tắt hẳn, kêu rõ | | | |
| Đóng ngắt tải | Điện áp trên tải ≥ 4,8 V | | | – |
| OLED | Thấy 0x3C | – | – | |

Ngày đo:

## Bảng 3.2. Sai số của DS18B20 (°C)

| Điểm đo | Nhiệt kế đối chứng | Phòng 1 | Sai số 1 | Phòng 2 | Sai số 2 |
| --- | --- | --- | --- | --- | --- |
| Nước đá đang tan | | | | | |
| Nước ở nhiệt độ phòng | | | | | |
| Nước ấm khoảng 50 °C | | | | | |

Nhiệt kế đối chứng (loại, độ chính xác):

## Bảng 3.3. Nền trong không khí sạch

| Đại lượng | Phòng 1 | Phòng 2 |
| --- | --- | --- |
| MQ-2: điện áp nền trung bình (V) | | |
| MQ-2: độ lệch chuẩn (% so với nền) | | |
| GP2Y1010: điện áp nền trung bình (V) | | |
| GP2Y1010: độ lệch chuẩn (V) | | |
| Tốc độ tăng nhiệt lớn nhất tự nhiên (°C/phút) | | |

Thời gian sấy, thời gian ghi, tên tệp:

## Bảng 3.4. Ngưỡng sau hiệu chuẩn

| Đầu vào | Thiết kế | Sau hiệu chuẩn | Lý do |
| --- | --- | --- | --- |
| Tốc độ tăng nhiệt (°C/phút) | 0,5 / 2 / 5 | | |
| Độ tăng khí (%) | 10 / 30 / 60 | | |
| Độ tăng khói (V) | 0,1 / 0,3 / 0,7 | | |

Giá trị đỉnh khi thử nhang ở 1 m (5 lần):
Ngày chốt ngưỡng, mã commit:

Bảng 3.5 và 3.6 là kết quả mô phỏng và tính toán, đã có trong báo cáo.

## Bảng 3.7. Thử chức năng (mỗi mục 10 lần)

| Chức năng | Số lần đạt | Ghi chú |
| --- | --- | --- |
| Kích mức 2 ở Phòng 1 | | |
| Kích mức 3 ở Phòng 1 | | |
| Định danh phòng sự cố | | |
| Hai phòng báo cùng lúc | | |
| Tắt còi tại phòng | | |
| Tăng mức khi đang tắt còi | | |
| Giữ mức 3 | | |
| Gửi Telegram | | |

## Bảng 3.8. Tính độc lập (mỗi sự cố 10 lần)

| Sự cố | Còi phòng đạt | Gateway đạt | Ghi chú |
| --- | --- | --- | --- |
| Mất Internet | | | |
| Mất Wi-Fi | | | |
| Mất LoRa | | | |
| Gateway tắt | | – | |
| Gateway khởi động lại | | | |
| Mất điện lưới | | | |
| Hỏng một cảm biến | | | |

## Bảng 3.9. Thời gian phản hồi (30 lần, giây)

| Đại lượng | Trung bình | Độ lệch chuẩn | Lớn nhất | Chỉ tiêu |
| --- | --- | --- | --- | --- |
| Còi phòng, do luật ngưỡng | | | | ≤ 5 |
| Còi phòng, do logic mờ | | | | ≤ 5 |
| Tin tới trung tâm | | | | ≤ 10 |
| Tin Telegram (tham khảo) | | | | – |

## Bảng 3.10. LoRa theo vị trí (500 gói)

| Vị trí | Khoảng cách (m) | RSSI (dBm) | SNR (dB) | PDR (%) | Giao tin sau phát lại (%) |
| --- | --- | --- | --- | --- | --- |
| Cùng phòng | | | | | |
| Cùng tầng, qua 1 tường | | | | | |
| Cùng tầng, qua 3 tường | | | | | |
| Khác 1 tầng | | | | | |
| Khác 3 tầng | | | | | |

## Bảng 3.11. Số lần báo cháy (mỗi kịch bản 20 lần)

| Kịch bản | Có cháy mô phỏng | Số lần thử hợp lệ | Luật ngưỡng đơn | Hai tầng |
| --- | --- | --- | --- | --- |
| Hơi cồn, không khói | Không | | | |
| Bụi khi quét phòng | Không | | | |
| Máy sấy tóc cách 1 m | Không | | | |
| Nấu ăn cách 2 m | Không | | | |
| Khói nhang tăng dần, không có nhiệt | Có | | | |
| Khói nhang dày và máy sấy | Có | | | |

## Bảng 3.12. So sánh hai phương pháp

| Chỉ số | Luật ngưỡng đơn | Hai tầng |
| --- | --- | --- |
| Tỉ lệ báo giả (%) | | |
| Tỉ lệ phát hiện (%) | | |
| Thời gian báo trung vị khi có cháy mô phỏng (s) | | |

## Bảng 3.13. Thời gian chạy pin (giờ)

Ước tính tính lại cho pin 1800 mAh.

| Bộ | Ước tính | Lần 1 | Lần 2 | Lần 3 | Dòng 5 V đo được (mA) |
| --- | --- | --- | --- | --- | --- |
| Nút phòng, giám sát | 4,7 | | | | |
| Nút phòng, báo động liên tục | 1,9 | | | | |
| Gateway, giám sát | 7,2 | | | | |

## Bảng 3.14. Thời gian phát hiện sự cố (10 lần, giây)

| Sự cố | Trung bình | Lớn nhất | Chỉ tiêu |
| --- | --- | --- | --- |
| Mất điện lưới | | | ≤ 2 |
| Một nút phòng mất kết nối | | | ≤ 100 |

## Bảng 3.15. Đối chiếu chỉ tiêu

| Chỉ tiêu | Yêu cầu | Đo được | Đạt | Nguyên nhân nếu không đạt |
| --- | --- | --- | --- | --- |
| Báo tại phòng | ≤ 5 s | | | |
| Báo tại Gateway | ≤ 10 s | | | |
| Nhận gói khi chưa phát lại | ≥ 95 % | | | |
| Giao tin sau phát lại | ≥ 99 % | | | |
| Phát hiện mất kết nối | ≤ 100 s | | | |
| Phát hiện mất điện lưới | ≤ 2 s | | | |
| Pin của nút phòng | ≥ 4 giờ | | | |
| Một nguồn nhiễu đơn lẻ | Không báo cháy | | | |
