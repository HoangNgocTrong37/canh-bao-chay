# Hệ thống cảnh báo cháy sớm đa cảm biến dùng LoRa

Mô hình cho khu nhà trọ, gồm **2 nút phòng** và **1 bộ trung tâm (Gateway)** nối với nhau bằng LoRa 433 MHz.

- **Nút phòng** đo nhiệt độ, khí và khói, tự đánh giá mức nguy hiểm, tự bật còi và ngắt tải, rồi gửi về Gateway.
- **Gateway** hiện trạng thái lên OLED và trang web, bật còi trung tâm, nhắn Telegram và ghi nhật ký.

> Mô hình học tập, chưa được kiểm định. Không dùng thay cho hệ thống báo cháy theo quy định.

## Có gì trong repo

| Thư mục | Nội dung |
| --- | --- |
| [`code_chinh/`](code_chinh) | Chương trình chính: `NutPhong` và `Gateway` |
| [`code_thu/`](code_thu) | 9 chương trình nhỏ để thử từng linh kiện |
| [`so_do/`](so_do) | Sơ đồ đấu nối và bảng nối từng dây |
| [`huong_dan/`](huong_dan) | Hướng dẫn lắp, thử, nạp mã, đo đạc và chạy mô phỏng |
| [`cong_cu/`](cong_cu) | Chương trình ghi log và tính số liệu trên máy tính |
| [`so_lieu/`](so_lieu) | Bảng kết quả đo và tệp log gốc |
| [`mo_phong_wokwi/`](mo_phong_wokwi) | Mã chạy mô phỏng trên Wokwi, **không nạp vào mạch thật** |

## Bắt đầu từ đâu

1. [Chuẩn bị linh kiện](huong_dan/1_linh_kien.md)
2. [Lắp và thử từng linh kiện](huong_dan/2_lap_va_thu_tung_buoc.md)
3. [Nạp và dùng chương trình chính](huong_dan/3_nap_va_dung_ma_chinh.md)
4. [Kịch bản chi tiết từng bước, kèm cách dò lỗi](huong_dan/5_kich_ban_chi_tiet.md)
5. [Hiệu chuẩn và đo đạc](huong_dan/7_hieu_chuan_va_do_dac.md)

Xem thêm: [tra cứu kỹ thuật](huong_dan/6_tra_cuu_ky_thuat.md), [hoàn thiện báo cáo](huong_dan/8_hoan_thien_bao_cao.md), [chạy mô phỏng trên Wokwi](huong_dan/4_mo_phong_wokwi.md) (không cần linh kiện).

## Làm cùng agent

Agent đọc [`AGENTS.md`](AGENTS.md) để biết cách hướng dẫn và [`TIEN_DO.md`](TIEN_DO.md) để biết đang làm tới đâu. Câu mở đầu mẫu:

> Đọc AGENTS.md và TIEN_DO.md, rồi hướng dẫn tôi làm bước tiếp theo. Mỗi lần một bước, chờ tôi gửi kết quả.

## Sơ đồ đấu nối

**Nút phòng** (lắp 2 bộ giống nhau)

![Sơ đồ nút phòng](so_do/nut_phong.png)

**Gateway**

![Sơ đồ Gateway](so_do/gateway.png)

Bản in A4 kèm bảng nối dây: [so_do_va_bang_noi_day.pdf](so_do/so_do_va_bang_noi_day.pdf)

## Tình trạng

- Tất cả chương trình đã biên dịch được với `esp32 by Espressif Systems` 3.3.13.
- Chương trình chính đã chạy thử trên Wokwi.
- **Chưa kiểm tra trên mạch thật.** Các ngưỡng cảnh báo cần hiệu chuẩn lại bằng cảm biến thật.

## Bảo mật

Tên Wi-Fi, mật khẩu và token Telegram được nhập qua Serial Monitor và lưu trong chip. **Không ghi chúng vào mã nguồn hoặc đưa lên repo.**
