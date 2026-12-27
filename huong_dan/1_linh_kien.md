# 1. Linh kiện

Số lượng tính cho 2 nút phòng và 1 Gateway.

## Mô-đun

| Món | Số lượng | Lưu ý |
| --- | --- | --- |
| ESP32 DevKit 30 chân, kèm đế mở rộng | 3 | |
| LoRa SX1278 Ra-02 433 MHz, kèm ăng-ten | 3 | Chỉ cấp 3,3 V |
| MQ-2 loại 4 chân | 2 | Trên vỏ có khắc MQ-2 |
| GP2Y1010AU0F | 2 | Cần cáp JST ZH 1.5 mm, 6 chân |
| DS18B20 dây chống nước | 2 | |
| OLED 0.96" I2C, 4 chân | 1 | Dùng cho Gateway |
| Còi chủ động 5 V, 3 chân | 3 | Loại kích mức thấp, nối qua S8050 |
| Mô-đun MOSFET D4184 (34 × 17 mm) | 2 | Có thể thay bằng S8050 nếu tải không quá 200 mA |
| Quạt hoặc đèn 5 V | 2 | Làm tải thử |

## Nguồn

| Món | Số lượng | Lưu ý |
| --- | --- | --- |
| Adapter 5 V | 3 | 1 A đủ để thử. Khi có UPS cần từ 2 A |
| Mô-đun UPS 5 V dùng 1 pin 18650 | 3 | Sạc không quá 1 A, rút nguồn vào mà đầu ra không bị ngắt |
| Pin 18650 3,7 V có mạch bảo vệ | 3 | |
| Công tắc nguồn | 3 | |
| Jack DC cái 5.5 × 2.1 mm loại vít | 3 | Nối adapter vào công tắc |

**Không** dùng mạch chỉ ghi "sạc dự phòng" thay cho UPS: loại này có thể ngắt điện vài giây khi chuyển sang pin và thường sạc quá mạnh.

## Linh kiện nhỏ

| Món | Cần dùng |
| --- | --- |
| Điện trở 150 Ω | 2 |
| Điện trở 330 Ω | 6 (thêm 2 nếu dùng S8050 thay MOSFET) |
| Điện trở 1 kΩ hoặc 1,2 kΩ | 5 |
| Điện trở 4,7 kΩ | 2 |
| Điện trở 10 kΩ | 7 |
| Điện trở 15 kΩ | 7 |
| Transistor S8050 | 5 (thêm 2 nếu thay MOSFET) |
| Tụ hóa 100 µF / 220 µF / 470 µF, từ 16 V | 3 / 2 / 3 |
| Tụ gốm 100 nF (104) | 3 |
| LED đỏ, LED xanh | 3 mỗi màu |
| Nút nhấn | 4 |
| Diode 1N4007 | 2, chỉ khi tải là quạt |

Ngoài ra cần breadboard, dây Dupont đủ ba loại, cáp USB có truyền dữ liệu và **đồng hồ vạn năng**.

## Vạch màu điện trở

| Giá trị | Loại 4 vạch | Loại 5 vạch |
| --- | --- | --- |
| 150 Ω | nâu – lục – nâu | nâu – lục – đen – đen |
| 330 Ω | cam – cam – nâu | cam – cam – đen – đen |
| 4,7 kΩ | vàng – tím – đỏ | vàng – tím – đen – nâu |
| 10 kΩ | nâu – đen – cam | nâu – đen – đen – đỏ |
| 15 kΩ | nâu – lục – cam | nâu – lục – đen – đỏ |

Vạch cuối là sai số nên không ghi ở đây. Vẫn nên đo lại từng con trước khi lắp.
