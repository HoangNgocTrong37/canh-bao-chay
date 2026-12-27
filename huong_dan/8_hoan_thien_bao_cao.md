# 8. Hoàn thiện quyển báo cáo

Báo cáo được viết trước khi mua linh kiện, nên một số chỗ khác với mô hình thật. Phần thực nghiệm còn để trống.

Quyển báo cáo **không nằm trong repo này**. Hỏi người dùng tệp hoặc đường dẫn khi cần sửa, và không đưa lên repo công khai.

## A. Sửa cho khớp với mô hình thật

Làm được ngay, không cần chờ số đo.

| Mục trong báo cáo | Đang ghi | Sửa thành |
| --- | --- | --- |
| 1.3.1, 1.3.3, Bảng 2.3, Bảng A.1 | ESP32 DevKitC V4, 38 chân | ESP32 DevKit 30 chân (ESP32-WROOM-32), kèm đế mở rộng |
| Bảng 2.3, mục 2.3.5 | Còi kích mức cao, GPIO điều khiển trực tiếp | Còi kích mức thấp, qua S8050 và 1,2 kΩ. GPIO27 mức thấp thì còi tắt hẳn |
| Bảng 2.4, Bảng 2.5, dòng GPIO27 | Nối thẳng | S8050 và điện trở 1,2 kΩ |
| Bảng 2.4, dòng GPIO32 | S8050 và 1 kΩ | S8050 và 1,2 kΩ |
| Mục 2.3.3, công thức dòng cực gốc | 2,6 mA; tỉ số 7,7 | (3,3 − 0,7) / 1200 ≈ 2,2 mA; 20 / 2,2 ≈ 9,2 |
| Bảng 2.3, 2.4, mục 1.5, 2.3.5, 3.1.1, Bảng 3.1 | MOSFET D4184 | Giữ nguyên nếu mua được. Dùng S8050 thì sửa hết và ghi giới hạn tải 200 mA |
| Mục 2.5.1, 2.5.2, Bảng A.1 | Adapter 5 V / 3 A, UPS ra 2 A | Loại thật đang dùng. Nêu rõ adapter có đủ vừa nuôi mạch vừa sạc hay không |
| Mục 2.5.3, Bảng 3.13, 3.15, Phụ lục B, kết luận Chương 2 | Pin 2500 mAh: 6,5 / 2,7 / 10 giờ | Pin 1800 mAh: xem phần tính lại bên dưới |
| Hình 2.2a, 2.2b, 2.3a, 2.3b, 2.4 | Theo thiết kế cũ; hình 2.2a và 2.3a còn vẽ **ngược chiều LED** | Thay bằng sơ đồ mới trong [`so_do/`](../so_do) |
| Bảng A.1 | Điện trở 1 kΩ: 5 con; S8050: 5 con | 1,2 kΩ và S8050: mỗi nút phòng 2, Gateway 1 (thêm 1 mỗi nút phòng nếu thay MOSFET) |
| Bảng A.1 | Đầu báo khói 9 V, pin 9 V | Đúng loại đã mua và loại pin của nó |
| Phụ lục B.5 | "Tắt công tắc và rút adapter trước khi thay pin" | Thêm: tháo tải khỏi ngõ ra UPS, vì pin vẫn cấp điện khi đã tắt công tắc |

**Tính lại thời gian chạy pin với 1800 mAh**

- Năng lượng dùng được: 1,8 × 3,7 × 0,85 ≈ 5,66 Wh
- Nút phòng, giám sát: 5,66 / 1,215 ≈ 4,7 giờ
- Nút phòng, báo động: 5,66 / 2,9 ≈ 1,9 giờ (tính cả tải 200 mA, trong khi ở mức 3 tải đã bị ngắt)
- Gateway, giám sát: 5,66 / 0,78 ≈ 7,2 giờ

Câu "nếu tính dư 1,5–2 W vẫn đạt chỉ tiêu 4 giờ" **không còn đúng**: kết quả là 2,8–3,8 giờ. Chỉ tiêu pin nút phòng ≥ 4 giờ vì vậy có thể không đạt. Phải đo rồi ghi kết quả thật, hoặc đổi sang pin dung lượng lớn hơn.

## B. Phần mềm đã làm xong

- Kết luận, bảng mức độ hoàn thành: dòng phần mềm đang ghi "Hoàn thành thiết kế, chưa lập trình". Sửa thành đã lập trình, biên dịch và chạy mô phỏng trên Wokwi. Chỉ ghi "đã chạy trên mô hình" khi đã thử thật.
- Thêm một phụ lục giới thiệu mã nguồn: cấu trúc hai chương trình, vài đoạn chính, đường dẫn repo nếu người dùng đồng ý công khai.
- Có thể thêm một mục ngắn về mô phỏng Wokwi vào 3.4, ghi rõ đó là mô phỏng.

## C. Điền kết quả thực nghiệm

Lấy từ [`so_lieu/bang_ket_qua.md`](../so_lieu/bang_ket_qua.md).

1. Điền các bảng 3.1–3.4 và 3.7–3.15.
2. Chèn ảnh thật cho Hình 3.1 và 3.2. Che mật khẩu trên OLED nếu có.
3. Dưới mỗi bảng thêm 2–3 câu nhận xét: đạt hay không, vì sao.
4. Vẽ thêm vài đồ thị từ log: nền 24 giờ, một lần thử nhang (x2, x3 và z theo thời gian), PDR theo vị trí.
5. Mục 3.7.1: đối chiếu chỉ tiêu. Mục 3.7.2: bổ sung hạn chế phát hiện khi đo.
6. Nếu đổi ngưỡng ở Bảng 3.4, kiểm tra lại Bảng 2.11, Bảng 2.13 và Bảng 3.5, hoặc ghi rõ các bảng đó dùng ngưỡng thiết kế.
7. Nếu số lần đo ít hơn dự kiến, sửa số lần ở tên bảng.

## D. Viết lại sau khi có số liệu

- Tóm tắt đầu quyển: thêm 2–3 con số đo được quan trọng nhất.
- Kết luận Chương 3 và Kết luận chung: thay các câu "bổ sung sau khi đo".
- Bảng mức độ hoàn thành: đổi "Chờ thực hiện" thành tình trạng thật.

## E. Rà trước khi nộp

- [ ] Xóa câu "Ghi chú bản nháp, xóa trước khi nộp" ở đầu Chương 3.
- [ ] Không còn ô trống, "chèn ảnh", "bổ sung sau khi đo".
- [ ] Số liệu giống nhau ở bảng, phần nhận xét, tóm tắt và kết luận.
- [ ] Số hình, số bảng, mục lục và tài liệu tham khảo đúng thứ tự.
- [ ] Không có token, mật khẩu Wi-Fi trong ảnh chụp và phụ lục.
- [ ] Nêu rõ mô hình chưa được kiểm định và không thay thế hệ thống báo cháy theo quy định.
- [ ] Đúng mẫu trình bày của trường: bìa, lề, cỡ chữ, số trang.

## F. Chuẩn bị bảo vệ

- Trình diễn ngắn: bật hệ thống, kích mức 2 và mức 3 ở Phòng 1, tắt Wi-Fi rồi kích lại, rút adapter.
- Quay sẵn video phòng khi mạch trục trặc.
- Câu hỏi hay gặp: vì sao dùng LoRa mà không dùng Wi-Fi; vì sao cần hai tầng; vì sao nấu ăn vẫn báo; ngưỡng lấy từ đâu; mất Gateway thì sao; khác gì với đầu báo khói bán sẵn. Trả lời bằng số đo trong báo cáo.
