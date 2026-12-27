# 3. Nạp và dùng chương trình chính

Làm sau khi đã [thử xong từng linh kiện](2_lap_va_thu_tung_buoc.md).

Trong thư mục [`code_chinh/`](../code_chinh) có hai chương trình: `NutPhong` cho hai nút phòng và `Gateway` cho bộ trung tâm. Mỗi thư mục là một sketch Arduino hoàn chỉnh. Giữ nguyên tên thư mục.

## 1. Cài đặt (làm một lần)

1. Cài Arduino IDE 2.
2. Vào **File > Preferences > Additional boards manager URLs**, dán:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Vào **Boards Manager**, cài **esp32 by Espressif Systems**. Đã biên dịch thử với bản 3.3.13 và 4.0.0.
4. Vào **Library Manager**, cài bốn thư viện:

| Thư viện | Bản đã thử | Dùng cho |
| --- | --- | --- |
| RadioLib | 8.0.0 và 7.8.1 | Cả hai |
| OneWire | 2.3.8 | Nút phòng |
| DallasTemperature | 4.1.0 | Nút phòng |
| U8g2 | 2.36.19 | Gateway |

## 2. Nạp chương trình

Chọn **Tools > Board > esp32 > ESP32 Dev Module** và chọn đúng cổng COM.

**Nút phòng**

1. Mở `NutPhong/NutPhong.ino`.
2. Mở tab `CauHinh.h`. Phòng 1 để `MA_NUT = 1`. Phòng 2 đổi thành `MA_NUT = 2`. Hai bộ trùng mã thì Gateway không phân biệt được phòng.
3. Nhấn Upload.

**Gateway**

1. Mở `Gateway/Gateway.ino`.
2. Chọn **Tools > Partition Scheme > No OTA (2MB APP/2MB SPIFFS)**. Bước này bắt buộc, nếu không IDE sẽ báo chương trình quá lớn.
3. Nhấn Upload.

Nếu IDE dừng ở dòng `Connecting...`, giữ nút **BOOT** trên bo cho tới khi bắt đầu nạp.

**Trước khi cấp điện, phải gắn ăng-ten LoRa.** Phát khi không có ăng-ten có thể làm hỏng module.

**Không nạp khi chân D34, D33 hoặc VN đang để hở**, vì chân hở gây báo cháy giả. Xem [bước 10](5_kich_ban_chi_tiet.md#bước-10-khóa-các-chân-đọc-trước-khi-nạp-mã-chính).

**Đã lắp UPS thì tháo dây OUT+ của UPS trước khi cắm USB.** Tắt công tắc chưa đủ, vì pin vẫn cấp điện.

## 3. Chạy lần đầu

Mở **Serial Monitor**, tốc độ **115200**, chọn kiểu xuống dòng **Newline**.

**Gateway:** gõ lần lượt các lệnh sau. Thông tin được lưu trong chip, không nằm trong mã nguồn.

```
wifi TEN_WIFI|MAT_KHAU
token MA_TOKEN_CUA_BOT
chat CHAT_ID
tele
```

Lệnh `tele` gửi một tin thử. Lấy token bằng cách nhắn cho @BotFather trên Telegram. Không đưa token vào báo cáo hoặc ảnh chụp màn hình.

Lần đầu bật, Gateway in vài dòng lỗi `littlefs` rồi tự định dạng vùng nhật ký. Đây là bình thường.

**Xem trang giám sát:** nối điện thoại vào mạng `BaoChay-XXXX` rồi mở `http://192.168.4.1`. Mật khẩu nằm ở trang thứ tư trên OLED (nhấn nút Menu ba lần).

**Nút phòng:** bật trong không khí sạch. MQ-2 mới cần sấy liên tục ít nhất 48 giờ trước lần dùng đầu. Mỗi lần bật nguồn phải chờ 5 phút thì MQ-2 mới được xét.

## 4. Đèn và nút

**Nút phòng**

| Tín hiệu | Ý nghĩa |
| --- | --- |
| Xanh sáng đều | An toàn, có liên kết Gateway |
| Xanh nháy chậm | Mất liên kết Gateway |
| Xanh nháy nhanh | Lỗi cảm biến hoặc lệch giá trị nền |
| Đỏ nháy chậm / nháy nhanh / sáng đều | Mức 1 / 2 / 3 |
| Đỏ và xanh luân phiên | Mức 3, đã hết nguy hiểm, chờ nhấn nút xác nhận |

Nhấn ngắn: tắt còi 2 phút, hoặc xác nhận khi đèn đỏ xanh luân phiên. Giữ 3 giây: tự kiểm tra còi, đèn, tải.

**Gateway**

- Nút Tắt còi: tắt tiếng còi trung tâm 2 phút.
- Nút Menu: nhấn ngắn để đổi trang, giữ 3 giây để tự kiểm tra.
- Đèn xanh nháy: mất kết nối một phòng, mất điện lưới hoặc lỗi LoRa.

## 5. Lệnh dùng cho Chương 3

| Mục trong báo cáo | Làm ở | Lệnh |
| --- | --- | --- |
| 3.2.1, Bảng 3.1 kiểm tra phần cứng | Cả hai | `test` |
| 3.2.2 đối chiếu Bảng 2.13 | Nút phòng | `mo` |
| 3.3.2 ghi nền 24 giờ, 3.6.3 ghi x1, x2, x3 | Nút phòng | `log 1`, lấy các dòng bắt đầu bằng `D,` |
| 3.5.2 kích mức 2 | Nút phòng | `gia 0 40 0.4 60` |
| 3.5.2 kích mức 3 | Nút phòng | `gia 6 80 0.8 60` |
| 3.5.3 tắt LoRa | Nút phòng | `lora 0`, bật lại `lora 1` |
| 3.6.1 thời gian phản hồi | Nút phòng | Dòng `M,`: hai cột cuối là T phòng và T trung tâm (ms) |
| 3.6.2 PDR, không phát lại | Nút phòng | `do 500 0` |
| 3.6.2 giao tin, có phát lại | Nút phòng | `do 500 1`, lấy cột phần trăm ở dòng `L,` |
| 3.6.2 RSSI, SNR, PDR | Gateway | `do xoa` trước khi đo, `do` sau khi đo |
| 3.6.4 thời gian chạy pin | Gateway | Tải `http://192.168.4.1/api/log` |

Lệnh `gia` tạo tín hiệu giả để thử chức năng và đo thời gian. Kết quả của nó **không** được dùng cho Bảng 3.11 và 3.12, vì hai bảng đó phải đo bằng khói, cồn và nhiệt thật.

Sau hiệu chuẩn (mục 3.3.3), sửa ngưỡng `DIEM_X1`, `DIEM_X2`, `DIEM_X3` trong `CauHinh.h` của nút phòng rồi nạp lại cả hai nút.

## 6. Lỗi thường gặp

| Hiện tượng | Nguyên nhân và cách xử lý |
| --- | --- |
| `LoRa: LOI`, thanh ghi 0x42 khác 0x12 | Sai dây SPI hoặc nguồn 3,3 V yếu. Kiểm tra NSS 5, SCK 18, MISO 19, MOSI 23, RST 17, DIO0 16 |
| Báo lỗi khí (cờ 0x10) dù MQ-2 đã nối | Điện áp AO dưới khoảng 0,35 V, ADC không đọc được. Đo AO bằng đồng hồ; nếu đúng là thấp thì phải đổi cầu phân áp và sửa `TI_LE_MQ2` |
| Báo lỗi khói (cờ 0x20) | Kiểm tra dây Vo, transistor S8050 và tụ 220 µF. Nếu Vo nền thật sự dưới 0,28 V thì ADC cũng không đọc được |
| Báo mất điện khi chỉ cắm USB | Đúng thiết kế: chân GPIO39 đo nguồn 5 V trước UPS, không đo cổng USB |
| Báo lệch nền (cờ 0x40) | Nền lúc bật khác nhiều so với lần trước. Chắc chắn phòng sạch rồi gõ `nen` |
| Telegram lỗi 401 / 400 | 401: sai token. 400: sai chat id, hoặc chưa nhắn tin cho bot lần nào |

Các tệp `GiaoThuc.h`, `BaoDong.h`, `SongLoRa.h` có trong cả hai thư mục và phải giống hệt nhau. Sửa ở một nơi thì chép sang nơi kia.

Mô hình phục vụ nghiên cứu, chưa được kiểm định và không thay thế hệ thống báo cháy theo quy định.
