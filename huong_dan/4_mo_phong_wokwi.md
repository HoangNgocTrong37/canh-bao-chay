# 4. Chạy mô phỏng trên Wokwi

- **Nút phòng:** https://wokwi.com/projects/484120141750985729
- **Gateway:** https://wokwi.com/projects/484120261824493569

Hai dự án chạy riêng. Ở mỗi dự án, chip SX1278 đóng vai đầu bên kia.

## Thao tác chung

1. Mở liên kết, bấm nút chạy màu xanh, đợi khoảng 1 phút để biên dịch.
2. Bấm vào vùng sơ đồ rồi nhấn phím `f` để thấy cả mạch.
3. Bấm vào chip để mở thanh trượt, bấm ra chỗ trống để đóng.
4. Gõ lệnh vào ô dưới Serial Monitor rồi nhấn Enter.
5. Khi nhấn nút trên sơ đồ, giữ khoảng nửa giây.

Xem đèn **COI** để biết còi có kêu không, vì còi của Wokwi im lặng ở mức 3.

## Nút phòng

Đợi Serial hiện `Da luu nen` (khoảng 30 giây) rồi làm lần lượt:

| Thao tác | Kết quả phải có |
| --- | --- |
| Gõ `test` | LoRa 0x12, nhiệt độ 28 °C, có số đo khí và khói |
| MQ-2: khí 60 %. GP2Y1010: khói 0,3 V | Mức 2, đèn COI nhấp nháy |
| Nhấn nút `Tat coi / Thu` | Đèn COI tắt, vẫn ở mức 2 |
| GP2Y1010: khói 2 V | Mức 3, đèn COI sáng liên tục, đèn TAI DC tắt |
| SX1278: `Gateway ao` = 0, đợi báo `MAT`, rồi đặt lại 1 | Đèn COI vẫn sáng khi mất Gateway; sau đó báo `TOT` |
| Khí và khói về 0, đợi hơn 30 giây, nhấn nút | Thoát mức 3, đèn TAI DC sáng lại |
| Gạt công tắc điện lưới, rồi gạt lại | Cuối dòng `D,` hiện 0x01, rồi về 0x00 |
| DS18B20: kéo lên 60 °C | Mức 3 |

## Gateway

Phòng 1 có thể hiện "đang chờ" khoảng 30 giây đầu.

| Thao tác | Kết quả phải có |
| --- | --- |
| Gõ `xem` | Trạng thái hai phòng |
| Gõ lệnh nối mạng ghi ở dưới bảng | Có IP, sau vài giây có giờ Việt Nam |
| SX1278: `Phong 1 ao: muc canh bao` = 2, rồi 3 | OLED đổi mức; đèn COI nhấp nháy, rồi sáng liên tục; Serial in tin Telegram |
| Nhấn `Tat coi` | Đèn COI tắt, đèn đỏ vẫn sáng |
| `Phong 2 ao: muc canh bao` = 3 | Đèn COI sáng lại |
| Mức của hai phòng về 0 | Báo hết báo động |
| Nhấn `Thu / Menu` nhiều lần | OLED đổi trang |
| Gạt công tắc điện lưới, rồi gạt lại | OLED hiện `MẤT ĐIỆN LƯỚI`, rồi `Điện lưới: có` |
| `Phong 2 ao: 0 tat nguon` = 0, đợi 95 giây mô phỏng | Báo mất kết nối phòng 2 |

Lệnh nối mạng (mạng ảo của Wokwi, không cần mật khẩu):

```
wifi Wokwi-GUEST|
```

Gateway chạy chậm khi có Wi-Fi, nên 95 giây mô phỏng có thể mất vài phút thật.

## Lưu ý

- Dự án công khai: không nhập token Telegram hay mật khẩu Wi-Fi thật.
- Tin Telegram chỉ in ra Serial, không gửi đi.
- Lệnh `mo` có thể in số sai do lỗi của Wokwi. Hãy kiểm tra lệnh này trên mạch thật.
- Không dùng số liệu mô phỏng cho các bảng đo của Chương 3.
- Nạp mạch thật bằng mã trong [`code_chinh/`](../code_chinh), không dùng mã trong `mo_phong_wokwi/`.
