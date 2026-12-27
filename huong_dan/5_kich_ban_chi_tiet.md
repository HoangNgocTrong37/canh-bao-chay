# 5. Kịch bản chi tiết từng bước

Dành cho agent dẫn người dùng, và cho người dùng muốn tự làm. Số bước 1–9 trùng với số trong tên chương trình ở [`code_thu/`](../code_thu).

**Thứ tự làm**

1. Phòng 1: bước 0 → 5.
2. Gateway: bước 1, 4, 5, 9.
3. Hai bộ cùng lúc: bước 6.
4. Phòng 1: bước 7 (khi có cáp), bước 8.
5. Bước 10 → 13 với phòng 1 và Gateway.
6. Phòng 2: làm lại bước 1 → 5, 7, 8, 10, 11, 12.
7. Bước 14 → 18.

Thiếu linh kiện của bước nào thì bỏ qua bước đó, ghi vào [`TIEN_DO.md`](../TIEN_DO.md) và làm tiếp. Bước 7, 8, 14 là ba bước dễ phải chờ nhất.

**Quy ước:** `D34` là chữ in trên bo ESP32. "Hàng S" là hàng chân tín hiệu trên đế mở rộng, "hàng G" là GND, "hàng V" là nguồn theo jumper. Serial Monitor luôn đặt **115200**, kiểu xuống dòng **Newline**.

---

## Bước 0. Chuẩn bị

**Phân loại linh kiện**

1. Đo từng điện trở, chia vào túi có ghi giá trị. Lắp nhầm ở cầu phân áp có thể hỏng ESP32. Bảng vạch màu ở [`1_linh_kien.md`](1_linh_kien.md).
2. Đọc chữ trên tụ hóa. Chân dài là +, vạch trắng là −.
3. Rút hết linh kiện và chân kim loại cũ khỏi breadboard.
4. Đọc nhãn cả 3 adapter: phải là **OUTPUT 5V**.
5. Cất pin riêng, bọc băng dính hai đầu dây.

**Kiểm tra breadboard:** đặt đồng hồ ở thang thông mạch, đo xem hai đường nguồn dọc có liền suốt chiều dài không. Nhiều loại bị ngắt ở giữa, khi đó phải nối thêm một dây.

**Xác định chân S8050:** cầm mặt phẳng hướng về mình, chân xuống dưới, thường là E – B – C từ trái sang. Kiểm tra bằng thang diode: que đỏ ở B, que đen lần lượt ở E và C, cả hai đều phải hiện khoảng 0,6–0,7.

**Đế ESP32:** gạt jumper về **3V3**. Đặt ESP32 đúng chiều, cổng USB cùng phía với các cổng nguồn của đế.

**Cài Arduino IDE:** theo [`2_lap_va_thu_tung_buoc.md`](2_lap_va_thu_tung_buoc.md#cài-đặt-arduino-ide).

**Đạt khi:** Arduino IDE thấy cổng COM lúc cắm ESP32 và nạp được `Thu_1_LED_Nut`.

---

## Bước 1. LED và nút nhấn

**Chương trình:** `Thu_1_LED_Nut`. Với Gateway, sửa `NUT = 26` thành `32`, thử xong sửa thành `33`.

**Đấu dây**

- D14 → 330 Ω → chân dài LED đỏ; chân ngắn → GND
- D13 → 330 Ω → chân dài LED xanh; chân ngắn → GND
- D26 → một chân nút nhấn; chân chéo đối diện → GND

**Phải thấy:** LED xanh nháy mỗi 0,5 giây. Nhấn nút thì LED đỏ sáng và Serial hiện:

```
BUOC 1: LED xanh nhap nhay, nhan nut thi LED do sang
Da nhan nut, lan thu 1
```

| Hiện tượng | Kiểm tra |
| --- | --- |
| LED không sáng | Đảo chiều LED; dây có cắm đúng hàng S không |
| LED đỏ luôn sáng | Nút nhấn cắm sai cặp chân. Xoay nút 90° hoặc dùng hai chân chéo nhau |
| Nhấn không ăn | Dây GND của nút |
| Serial toàn ký tự lạ | Sai tốc độ, chỉnh về 115200 |

---

## Bước 2. DS18B20

**Chương trình:** `Thu_2_DS18B20`. Thư viện: OneWire, DallasTemperature.

**Đấu dây**

- Dây đỏ → 3V3
- Dây đen → GND
- Dây vàng → D4
- Điện trở 4,7 kΩ: một đầu ở D4, đầu kia ở 3V3

**Phải thấy:** `Nhiet do: 25.31 do C`, gần với nhiệt độ phòng. Nắm đầu dò trong tay thì tăng dần.

| Hiện tượng | Kiểm tra |
| --- | --- |
| `KHONG THAY CAM BIEN` | Điện trở 4,7 kΩ có nối đúng giữa D4 và 3V3 không; dây vàng |
| Luôn hiện 85.00 | Nguồn chập chờn, cắm lại dây đỏ |
| Đầu dò nóng lên | Ngược dây đỏ và đen. **Rút điện ngay** |

---

## Bước 3. MQ-2

**Chương trình:** `Thu_3_MQ2`.

**Đấu dây, làm đúng thứ tự**

1. VCC → 5V (chân VIN), GND → GND. DO để trống.
2. AO → 15 kΩ → điểm giữa. Điểm giữa → 10 kΩ → GND. **Chưa nối vào D34.**
3. Cấp điện, đo điện áp điểm giữa so với GND. Phải **dưới 2,4 V**.
4. Rút điện, nối điểm giữa → D34, cấp điện lại.

**Phải thấy:** `Tai D34: 0.52 V   Tai AO: 1.30 V` (số thực tế khác nhau tùy cảm biến). Số giảm dần rồi ổn định sau khoảng 5 phút. Đưa bông thấm cồn lại gần thì tăng, bỏ ra thì giảm.

| Hiện tượng | Kiểm tra |
| --- | --- |
| `QUA CAO, rut day D34` | Rút dây D34 ngay. Hai điện trở bị đảo hoặc sai giá trị |
| Luôn 0 V | Dây AO; cảm biến có ấm lên không |
| Ổn định nhưng AO dưới 0,35 V | ADC không đọc được mức thấp. Xem mục "MQ-2 quá thấp" ở [tài liệu tra cứu](6_tra_cuu_ky_thuat.md#mq-2-quá-thấp) |
| ESP32 khởi động lại liên tục | Cáp hoặc cổng USB yếu, vì MQ-2 cần khoảng 165 mA |

Cảm biến ấm lên là bình thường. MQ-2 mới cần sấy tổng cộng ít nhất 48 giờ trước khi hiệu chuẩn, có thể bắt đầu sấy từ bây giờ, có người trông.

---

## Bước 4. Còi

**Chương trình:** `Thu_4_Coi`.

**Đấu dây**

- Còi: VCC → 5V, GND → GND
- S8050: E → GND
- S8050: C → I/O của còi
- S8050: B → 1,2 kΩ → D27

**Phải thấy:** kêu 0,2 giây, im 3 giây, Serial hiện `KEU` rồi `IM`.

| Hiện tượng | Kiểm tra |
| --- | --- |
| Kêu liên tục | Sai chân S8050, hoặc I/O đang nối thẳng D27 |
| Kêu ngược (kêu 3 giây, im 0,2 giây) | Chưa qua S8050 |
| Không kêu | Chạm dây I/O xuống GND. Còi kêu thì lỗi ở S8050 hoặc điện trở; không kêu thì xem VCC |

Tem trắng trên còi làm giảm âm lượng, bóc ra khi lắp thật.

---

## Bước 5. LoRa: đọc mã chip

**Chương trình:** `Thu_5_LoRa`. Chưa phát sóng.

**Trước khi cắm:** đo chân 3V3 của ESP32, phải 3,2–3,4 V. Ăng-ten đã gắn vào bo LoRa.

**Đấu dây:** 8 dây cái–cái, theo bảng LoRa ở [`2_lap_va_thu_tung_buoc.md`](2_lap_va_thu_tung_buoc.md#lora-sx1278-ra-02-bo-8-chân). Soi kỹ GND và 3V3, hai chân này nằm cạnh nhau.

**Phải thấy:** `Ma chip doc duoc: 0x12  -> DAU DAY DUNG`, lặp lại mỗi 2 giây.

| Hiện tượng | Kiểm tra |
| --- | --- |
| `0x00` hoặc `0xFF` | 3V3, GND, rồi tới MISO, MOSI, SCK, NSS |
| Lúc đúng lúc sai | Dây lỏng hoặc dài quá 20 cm |
| Vẫn không được | Thử module LoRa khác với cùng bộ dây để biết lỗi do dây hay do module |

---

## Bước 6. LoRa: gửi và nhận

**Chương trình:** `Thu_6_LoRa_GuiNhan`, nạp **cùng một chương trình** vào hai ESP32. Thư viện: RadioLib.

**Trước khi chạy:** thêm tụ 100 µF và 100 nF giữa 3V3 và GND, sát LoRa. Hai bộ cách nhau ít nhất 1 m.

**Phải thấy ở cả hai bên:**

```
LoRa san sang
GUI : Xin chao so 1   xong
NHAN: Xin chao so 3   RSSI -45 dBm   SNR 9.5 dB
```

Thỉnh thoảng lỡ một tin là bình thường, vì hai bên có thể phát trùng lúc.

| Hiện tượng | Kiểm tra |
| --- | --- |
| `LoRa KHONG CHAY, ma loi -2` | Không thấy chip, quay lại bước 5 |
| Có `GUI ... LOI` | Dây DIO0 (D16) |
| Bên nào cũng gửi nhưng không bên nào nhận | Dây DIO0; ăng-ten; hai bộ đặt quá sát nhau |
| ESP32 khởi động lại khi gửi | Thiếu tụ 100 µF, nguồn 3,3 V yếu |

---

## Bước 7. GP2Y1010

**Chương trình:** `Thu_7_GP2Y1010`. Cần cáp JST ZH 1.5 mm, 6 chân.

**Xác định chân 1:** cắm cáp vào cảm biến, chụp ảnh, đối chiếu với hình trong datasheet Sharp GP2Y1010AU0F. **Không dựa vào màu dây.** Chưa chắc chắn thì chưa cấp điện.

**Đấu dây, làm đúng thứ tự**

1. Chân 1 → 150 Ω → 5V. Chân 1 → tụ 220 µF (cực +), cực − → GND.
2. Chân 2 → GND, chân 4 → GND.
3. Chân 6 → 5V.
4. Chân 3 → C của S8050 (con thứ hai). E → GND. B → 1,2 kΩ → D32.
5. Chân 5 → 10 kΩ → điểm giữa. Điểm giữa → 15 kΩ → GND. **Chưa nối vào D33.**
6. Cấp điện, đo điểm giữa, phải dưới 3 V. Rút điện, nối điểm giữa → D33.

**Phải thấy:** `Vo = 0.85 V` hoặc số khác, khá ổn định trong không khí sạch. Đưa que nhỏ hoặc khói nhang vào lỗ cảm biến thì tăng rõ, bỏ ra thì trở về.

| Hiện tượng | Kiểm tra |
| --- | --- |
| Luôn gần 0 V | Chân 6 có 5V không; chân 3 và S8050; đếm lại số chân |
| Không đổi khi đưa que vào | LED bên trong không sáng: chân 1, 3, S8050, điện trở 150 Ω |
| Số nhảy mạnh | Thiếu hoặc ngược tụ 220 µF; ánh sáng mạnh chiếu vào lỗ |

---

## Bước 8. Tải 5 V

**Chương trình:** `Thu_8_Tai`.

**Cách A, mô-đun MOSFET D4184:** D25 → TRIG, GND → GND, 5V → VIN+, GND → VIN−, tải vào OUT+ và OUT−.

**Cách B, S8050, chỉ khi tải không quá 200 mA:** D25 → 330 Ω → B; E → GND; C → dây âm của tải; dây dương → 5V. Tải là quạt thì thêm 1N4007 song song, đầu có vạch về phía 5V.

**Phải thấy:** tải chạy 5 giây, tắt 5 giây. Trong mã chính, tải **chạy bình thường và bị ngắt khi lên mức 3**.

| Hiện tượng | Kiểm tra |
| --- | --- |
| Không chạy | Nối thẳng tải vào 5V và GND xem tải có tốt không |
| Chạy yếu | Đo điện áp trên tải. Dưới 4,5 V thì nguồn yếu hoặc tải quá lớn cho S8050 |
| S8050 nóng | Tải vượt 200 mA, chuyển sang MOSFET |

---

## Bước 9. OLED (chỉ Gateway)

**Chương trình:** `Thu_9_OLED`. Thư viện: U8g2.

**Đấu dây:** đọc chữ in trên OLED, vì thứ tự GND và VCC khác nhau tùy hãng. VCC → 3V3, GND → GND, SCL → D22, SDA → D21.

**Phải thấy:** màn hình hiện `OLED CHAY OK` và số giây. Serial hiện `Thay thiet bi I2C o dia chi 0x3C`.

| Hiện tượng | Kiểm tra |
| --- | --- |
| `KHONG THAY MAN HINH` | Đảo SDA và SCL; nguồn |
| Địa chỉ là 0x3D | Mã chính tìm 0x3C. Phải sửa `timOled()` trong `Gateway.ino` |
| Thấy địa chỉ nhưng hình lệch hoặc nhiễu | Màn hình có thể dùng SH1106. Đổi kiểu `U8G2_SSD1306_...` thành `U8G2_SH1106_...` ở cả chương trình thử và `Gateway.ino` |

---

## Bước 10. Khóa các chân đọc trước khi nạp mã chính

**Bắt buộc.** Mã chính đọc D34, D33 và VN liên tục. Chân để hở đọc số ngẫu nhiên và có thể gây báo cháy giả.

| Chân | Bộ | Nếu đã lắp cảm biến | Nếu chưa lắp |
| --- | --- | --- | --- |
| D34 | Nút phòng | Giữ nguyên cầu 15 kΩ / 10 kΩ | Nối D34 → 10 kΩ → GND |
| D33 | Nút phòng | Giữ nguyên cầu 10 kΩ / 15 kΩ | Nối D33 → 15 kΩ → GND |
| VN | Cả ba bộ | – | Chưa có UPS: VIN → 10 kΩ → VN, và VN → 15 kΩ → GND |

Kết quả khi làm đúng:

- D34 hoặc D33 kéo xuống GND: mã báo lỗi cảm biến (cờ `0x10`, `0x20`), LED xanh nháy nhanh. Các cảm biến còn lại vẫn hoạt động. Đây là kết quả đúng.
- VN lấy tạm từ VIN: mã hiểu là đang có điện lưới. Đo VN phải khoảng 2,8–3,1 V.

---

## Bước 11. Nạp mã chính, thử từng bộ

Cài đặt chi tiết ở [`3_nap_va_dung_ma_chinh.md`](3_nap_va_dung_ma_chinh.md).

### 11a. Nút phòng

1. Trong `code_chinh/NutPhong/CauHinh.h`: phòng 1 để `MA_NUT = 1`, phòng 2 sửa thành `2`.
2. Nạp, mở Serial. Phải thấy:

```
# NUT PHONG 1 - khoi dong, ly do reset 1
# LoRa: san sang (ma 0), thanh ghi phien ban 0x12
D,5012,25.31,0.00,1.302,0.000,0.0,0.861,0.860,0.001,10.0,0,0,0x02
```

3. Gõ `log 0` để dừng các dòng `D,` cho dễ nhìn. Gõ `log 1` để bật lại.
4. Gõ `test`. Còi, LED chạy và tải ngắt trong 2 giây. Ghi kết quả vào Bảng 3.1:

```
LoRa:     thanh ghi 0x42 = 0x12 (dung la 0x12)
DS18B20:  ma ROM 28..., CRC dung, 25.31 do C
MQ-2:     GPIO34 = 0.52 V (phai <= 2,0 V), tai chan AO = 1.30 V
GP2Y1010: tai chan Vo = 0.86 V
          do rong xung LED = 340 us (yeu cau 320 +/- 20)
Nguon:    GPIO39 = 2.95 V (co dien khoang 3,0 V; mat dien gan 0 V)
```

5. Gõ `mo`. Hai cột số phải lệch nhau **không quá 1**: 10; 35; 35; 53,8; 62,3; 69,3; 90.
6. Thử mức 2: gõ `gia 0 40 0.4 60`. Sau khoảng 3 giây hiện `# TANG MUC 0 -> 2`, còi kêu ngắt quãng, LED đỏ nháy nhanh.
7. Nhấn nút: `# Tat coi 2 phut, canh bao van giu`.
8. Đợi hết 60 giây tín hiệu giả và thêm khoảng 30 giây, mức tự hạ.
9. Thử mức 3: gõ `gia 6 80 0.8 60`. Còi kêu liên tục, LED đỏ sáng đều, **tải bị ngắt**.
10. Đợi hết tín hiệu giả và thêm khoảng 30 giây, hai LED sáng luân phiên. Nhấn nút: `# Da xac nhan, thoat muc 3`, tải chạy lại.

Lúc này chưa có Gateway nên LED xanh nháy chậm và Serial báo `# Lien ket Gateway: MAT`. Đó là bình thường.

**Độ rộng xung LED** ngoài khoảng 300–340 µs: ghi số thật vào `TIEN_DO.md`. Xem [tài liệu tra cứu](6_tra_cuu_ky_thuat.md#xung-led-gp2y1010-quá-dài).

### 11b. Gateway

1. Chọn **Tools > Partition Scheme > No OTA (2MB APP/2MB SPIFFS)**. Không chọn thì báo chương trình quá lớn.
2. Nạp, mở Serial. Phải thấy:

```
# GATEWAY - khoi dong, ly do reset 1
# Mang cua Gateway: BaoChay-XXXX, mat khau ........, trang giam sat http://192.168.4.1
# LoRa: san sang (ma 0), thanh ghi phien ban 0x12
# Nhat ky trong flash: san sang
```

Lần đầu có vài dòng lỗi `littlefs`, sau đó tự hết. **Dòng thứ hai có mật khẩu, che lại khi chụp ảnh.**

3. Gõ `test`: LoRa `0x12`, OLED `co tra loi`, nguồn khoảng 3 V, còi và LED chạy 2 giây.
4. OLED trang 1 hiện `P1 đang chờ`, `P2 đang chờ`, `Điện lưới: có`. Nhấn nút Menu để đổi 4 trang. Giữ Menu 3 giây để tự kiểm tra.
5. Sau 95 giây không có phòng nào: hiện `MẤT KẾT NỐI`, còi bíp 3 tiếng ngắn, LED xanh nháy. Đó là đúng thiết kế.

---

## Bước 12. Ghép nút phòng với Gateway

1. Bật Gateway trước, rồi bật nút phòng. Hai bộ cách nhau ít nhất 1 m.
2. Nút phòng phải hiện `# Lien ket Gateway: TOT`, LED xanh sáng đều (nếu không có lỗi cảm biến).
3. Trên Gateway gõ `xem`, phải thấy dòng `# Phong 1: muc 0, T=..., RSSI ..., SNR ...`. OLED hiện `P1 An toàn 25°`.
4. Trên nút phòng gõ `gia 0 40 0.4 60`. Còi Gateway kêu ngắt quãng, OLED hiện `PHÒNG 1`, `CẢNH BÁO`. Nút phòng in một dòng `M,...`.
5. Nhấn nút Tắt còi trên Gateway: còi trung tâm im, mức cảnh báo vẫn giữ, còi phòng không bị ảnh hưởng.
6. Rút điện nút phòng: trong vòng 100 giây Gateway báo `MẤT KẾT NỐI` và bíp 3 tiếng.
7. Có phòng 2: kích cả hai phòng cùng lúc, OLED phải hiện cả hai.

| Hiện tượng | Kiểm tra |
| --- | --- |
| Luôn `MAT` | Cả hai bộ đều `LoRa: san sang` chưa; hai bộ có cùng phiên bản mã không |
| Gateway hiện sai phòng, hoặc hai phòng lẫn nhau | Quên sửa `MA_NUT = 2` cho phòng 2 |
| Lúc được lúc mất | Tụ 100 µF ở LoRa; ăng-ten; kim loại chắn giữa hai bộ |

---

## Bước 13. Wi-Fi, web, Telegram

Người dùng **tự gõ** các lệnh có mật khẩu và token. Agent không hỏi giá trị.

1. **Wi-Fi:** `wifi TEN_WIFI|MAT_KHAU`. Phải hiện `# Wi-Fi nha tro: da noi, IP 192.168.x.x`. ESP32 chỉ dùng được mạng **2,4 GHz**.
2. **Web tại chỗ:** điện thoại nối mạng `BaoChay-XXXX` (mật khẩu ở OLED trang 4), mở `http://192.168.4.1`. Điện thoại báo "không có Internet" thì chọn vẫn giữ kết nối. Khi Gateway đã vào Wi-Fi nhà, máy cùng mạng mở được bằng IP ở trên.
3. **Tạo bot Telegram:** nhắn `/newbot` cho **@BotFather**, làm theo hướng dẫn, nhận token.
4. **Lấy chat id:** nhắn một câu bất kỳ cho bot vừa tạo, rồi mở `https://api.telegram.org/bot<TOKEN>/getUpdates` trên trình duyệt, tìm số sau `"chat":{"id":`.
5. Gõ `token ...`, `chat ...`, rồi `tele`. Phải hiện `# Telegram: gui duoc (ma 200)` và điện thoại nhận tin.
6. Kích mức 2 và mức 3 từ nút phòng, xem tin có đúng phòng, đúng mức.
7. **Nhật ký:** mở `http://192.168.4.1/api/log` để tải tệp CSV.

| Mã Telegram | Nguyên nhân |
| --- | --- |
| 0 | Chưa nhập token hoặc chat id |
| −1 hoặc số âm khác | Không có mạng, hoặc mạng chặn Telegram |
| 400 | Sai chat id, hoặc chưa nhắn cho bot lần nào |
| 401 | Sai token |

---

## Bước 14. UPS, pin và báo mất điện

Làm sau khi mọi thứ đã chạy tốt bằng USB. Đọc lại phần an toàn pin trong [`AGENTS.md`](../AGENTS.md).

### 14a. Kiểm tra riêng UPS, chưa nối vào mạch

1. Đo từng viên pin: phải **3,0–4,2 V**. Dưới 2,5 V thì không dùng.
2. Đo cực dây pin bằng đồng hồ, không tin vào màu dây hay chiều giắc cắm.
3. Dây đỏ → B+, dây đen → B−. Nếu chưa có điện ra, cắm nguồn vào một lần để mạch bảo vệ mở.
4. Đo đầu ra khi có và không có nguồn vào: phải **4,9–5,1 V** trong cả hai trường hợp.
5. Sờ nhẹ mô-đun và pin sau 15 phút sạc: ấm là được, nóng rát là dừng.

Khi UPS vừa sạc vừa nuôi mạch, nguồn vào cần **5 V từ 2 A**. Adapter 1 A không đủ.

### 14b. Nối vào mạch

```
Adapter 5V → công tắc → điểm 5V_IN → UPS → đường +5V → VIN, MQ-2, GP2Y1010, còi, tải
                             │
                             └→ 10 kΩ → VN → 15 kΩ → GND
```

- Tháo dây tạm VIN → 10 kΩ → VN của bước 10. Chuyển đầu 10 kΩ về điểm **5V_IN**, trước UPS.
- Thêm tụ 470 µF giữa +5V và GND.
- Rút cáp USB trong lúc thử, vì USB cũng cấp điện cho ESP32.
- Từ bước này, **tắt công tắc không ngắt được điện** vì còn pin. Trước khi sửa dây hoặc cắm USB, tháo dây OUT+ của UPS. Cách làm ở [tài liệu tra cứu](6_tra_cuu_ky_thuat.md#đã-lắp-ups-mà-cần-cắm-usb).

### 14c. Thử mất điện

1. Tắt công tắc: trong 2 giây Gateway phải báo mất điện (OLED `MẤT ĐIỆN LƯỚI`, hoặc trang của phòng hiện `PIN`).
2. Bật lại: báo có điện.
3. Lặp **10 lần**. Không bộ nào được khởi động lại.

**Cách biết ESP32 có khởi động lại không** khi không cắm USB:

- Nút phòng: trong nhật ký CSV của Gateway xuất hiện dòng có `loai = 1` (gói khởi động).
- Gateway: OLED trở về trang 1 và hiện `đang chờ`.

| Hiện tượng | Kiểm tra |
| --- | --- |
| ESP32 khởi động lại khi rút nguồn | UPS chuyển nguồn có gián đoạn. Thử tăng tụ lên 1000 µF; không được thì đổi UPS |
| Mất điện nhưng vẫn báo có điện | Đo VN sau khi tắt công tắc. Vẫn khoảng 3 V là UPS đẩy điện ngược: thêm diode Schottky 1N5819 giữa điểm 5V_IN và đầu vào UPS, vạch về phía UPS |
| Cảnh báo mất điện khi chỉ cắm USB | Đúng thiết kế |

---

## Bước 15. Hàn mạch, lắp hộp

Chỉ làm khi cả hệ thống đã chạy ổn trên breadboard ít nhất một ngày.

1. Hàn đế cắm cho ESP32 và LoRa để tháo lắp được.
2. Hàn đường 5V, 3V3, GND trước. Đo thông mạch: 5V, 3V3 và GND **không được chạm nhau**. Đo điện áp khi chưa cắm ESP32.
3. Hàn cầu phân áp, transistor, điện trở, tụ. Mỗi phần xong chạy lại chương trình thử tương ứng.
4. Hộp nút phòng có lỗ thông khí ở hai mặt đối diện.
5. DS18B20 đặt **ngoài hộp**, xa MQ-2, vì MQ-2 tỏa nhiệt.
6. GP2Y1010 không đặt sát MQ-2.
7. Ăng-ten đưa ra ngoài hộp, dây tín hiệu cảm biến đi xa ăng-ten và dây tải.
8. Pin cố định chắc, không cấn dây, cách xa MQ-2.
9. Đầu báo khói độc lập lắp riêng, không nối dây với nút phòng.
10. Chụp ảnh mạch và hộp cho Hình 3.1, 3.2 của báo cáo.

---

## Bước 16, 17. Hiệu chuẩn và đo đạc

Theo [`7_hieu_chuan_va_do_dac.md`](7_hieu_chuan_va_do_dac.md).

## Bước 18. Cập nhật báo cáo

Theo [`8_hoan_thien_bao_cao.md`](8_hoan_thien_bao_cao.md).
