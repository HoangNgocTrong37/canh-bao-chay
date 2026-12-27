# 2. Lắp và thử từng linh kiện

Nguyên tắc: **thử từng món, đạt rồi mới lắp thêm món tiếp theo.** Món đã đạt thì để nguyên trên mạch. Nguồn dự phòng và pin làm cuối cùng.

Xem sơ đồ ở [`so_do/`](../so_do). Cách đấu của từng món cũng ghi ở đầu mỗi tệp trong [`code_thu/`](../code_thu).

## An toàn

1. **Rút USB và nguồn trước khi cắm hoặc đổi dây.**
2. Soi lại 5V, 3V3 và GND rồi mới cấp điện.
3. **Chân tín hiệu của ESP32 chỉ chịu khoảng 3,3 V.** MQ-2 và GP2Y1010 phải qua hai điện trở chia áp. Đo điểm giữa thấy dưới 3 V rồi mới nối vào ESP32.
4. LoRa chỉ cấp **3,3 V**. Gắn ăng-ten trước khi cho phát.
5. Đế ESP32: gạt jumper về **3V3**. Không cắm adapter 5 V vào jack tròn của đế, vì jack này thường cần từ 6,5 V.
6. Không nối thẳng nguồn 5 V vào pin 3,7 V. Pin phải sạc qua mạch sạc hoặc UPS.
7. Có mùi khét hoặc linh kiện nóng rát thì rút điện ngay.

## Cài đặt Arduino IDE

1. Cài Arduino IDE 2. Vào **Boards Manager**, cài **esp32 by Espressif Systems**.
2. Vào **Library Manager**, cài **OneWire**, **DallasTemperature**, **RadioLib**, **U8g2**.
3. Cắm cáp vào cổng USB **trên bo ESP32**, không phải cổng trên đế.
4. Chọn **Tools > Board > ESP32 Dev Module**, chọn cổng COM, bấm **Upload**.
5. Mở **Serial Monitor**, tốc độ **115200**.

| Bị kẹt | Cách xử lý |
| --- | --- |
| Không thấy cổng COM | Đổi cáp khác, vì nhiều cáp chỉ sạc được. Vẫn không có thì cài driver CH340 |
| Đứng ở `Connecting...` | Giữ nút **BOOT** đến khi bắt đầu nạp |

## Nút phòng

| Bước | Chương trình | Đấu dây | Đạt khi |
| --- | --- | --- | --- |
| 1 | [`Thu_1_LED_Nut`](../code_thu/Thu_1_LED_Nut) | D14 → 330 Ω → LED đỏ; D13 → 330 Ω → LED xanh; D26 → nút → GND | LED xanh nháy, nhấn nút thì LED đỏ sáng |
| 2 | [`Thu_2_DS18B20`](../code_thu/Thu_2_DS18B20) | Đỏ → 3V3, đen → GND, vàng → D4; 4,7 kΩ giữa D4 và 3V3 | Hiện nhiệt độ phòng, nắm tay vào thì tăng |
| 3 | [`Thu_3_MQ2`](../code_thu/Thu_3_MQ2) | VCC → 5V; AO → 15 kΩ → D34; D34 → 10 kΩ → GND; DO để trống | Số ổn định sau 5 phút, đưa bông thấm cồn lại gần thì tăng |
| 4 | [`Thu_4_Coi`](../code_thu/Thu_4_Coi) | D27 → 1,2 kΩ → B của S8050; E → GND; C → I/O của còi; VCC còi → 5V | Kêu 0,2 giây, im 3 giây |
| 5 | [`Thu_5_LoRa`](../code_thu/Thu_5_LoRa) | Xem bảng LoRa bên dưới | Hiện `0x12 -> DAU DAY DUNG` |

## Gateway

| Bước | Chương trình | Đấu dây | Đạt khi |
| --- | --- | --- | --- |
| 4, 5 | Giống nút phòng | Còi và LoRa giống nút phòng | Giống trên |
| 9 | [`Thu_9_OLED`](../code_thu/Thu_9_OLED) | VCC → 3V3, GND → GND, SCL → D22, SDA → D21 | Màn hình hiện `OLED CHAY OK` |
| 6 | [`Thu_6_LoRa_GuiNhan`](../code_thu/Thu_6_LoRa_GuiNhan) | Nạp cùng chương trình vào **cả hai bộ**, đặt cách nhau ít nhất 1 m | Bên này báo `GUI`, bên kia báo `NHAN` |

Hai nút nhấn của Gateway nằm ở **D32** (Tắt còi) và **D33** (Thử / Menu), không phải D26.

## Quay lại nút phòng

| Bước | Chương trình | Đấu dây | Đạt khi |
| --- | --- | --- | --- |
| 7 | [`Thu_7_GP2Y1010`](../code_thu/Thu_7_GP2Y1010) | Xem bảng GP2Y1010 bên dưới | Đưa khói lại gần thì số tăng |
| 8 | [`Thu_8_Tai`](../code_thu/Thu_8_Tai) | D25 → TRIG của MOSFET | Tải chạy 5 giây, tắt 5 giây |
| 10 | Chưa nạp gì | Chân D34, D33, VN nào chưa dùng thì nối theo [bước 10](5_kich_ban_chi_tiet.md#bước-10-khóa-các-chân-đọc-trước-khi-nạp-mã-chính) | Không chân nào trong ba chân này để hở |
| 11, 12 | [`NutPhong`](../code_chinh/NutPhong) và [`Gateway`](../code_chinh/Gateway) | Giữ nguyên dây | Gateway hiện dữ liệu của phòng |
| 14 | Giữ chương trình chính | Lắp UPS, pin; 5V trước UPS → 10 kΩ → VN; VN → 15 kΩ → GND | Rút adapter mà ESP32 không khởi động lại |

Từng bước chi tiết kèm cách dò lỗi: [kịch bản chi tiết](5_kich_ban_chi_tiet.md).

Lắp nút phòng thứ hai y hệt, nhớ sửa `MA_NUT = 2` trong `CauHinh.h` trước khi nạp.

### LoRa SX1278 Ra-02, bo 8 chân

Xếp theo mặt sau của bo, chữ xuôi chiều, hàng chân nằm bên trái:

| Cột ngoài (sát mép bo) | Cột trong |
| --- | --- |
| MISO → D19 | DIO0 → D16 (RX2) |
| SCK → D18 | MOSI → D23 |
| RST → D17 (TX2) | NSS → D5 |
| GND → GND | 3V3 → 3V3 |

Dùng dây cái–cái dài 10–20 cm, không cắm bo này xuống breadboard. Khi cho phát sóng, thêm tụ 100 µF và 100 nF giữa 3V3 và GND.

### GP2Y1010AU0F

Đếm theo **số chân**, không theo màu dây.

| Chân | Nối tới |
| --- | --- |
| 1 (V-LED) | 150 Ω lên 5V, và tụ 220 µF xuống GND (cực + ở chân 1) |
| 2 (LED-GND) | GND |
| 3 (LED) | Cực C của S8050; E → GND; B → 1,2 kΩ → D32 |
| 4 (S-GND) | GND |
| 5 (Vo) | 10 kΩ → D33; D33 → 15 kΩ → GND |
| 6 (Vcc) | 5V |

### Dùng S8050 thay mô-đun MOSFET

Chỉ dùng khi tải **không quá 200 mA**.

- D25 → 330 Ω → B; E → GND; C → dây âm của tải; dây dương của tải → 5V.
- Tải là quạt: thêm diode 1N4007 song song với quạt, đầu có vạch về phía 5V.

## Lưu ý khi thử khí và khói

- MQ-2 mới cần sấy liên tục ít nhất 48 giờ trước khi lấy ngưỡng.
- Chỉ dùng bông thấm cồn, không xịt gas. Làm chỗ thoáng, xa lửa và xa pin.
- S8050 thường xếp chân E – B – C khi nhìn vào mặt phẳng, chân hướng xuống. Nên đo lại trước khi hàn.
