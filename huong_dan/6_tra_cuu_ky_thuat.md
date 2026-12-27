# 6. Tra cứu kỹ thuật

Mọi con số ở đây lấy từ mã trong [`code_chinh/`](../code_chinh). Nếu khác nhau thì tin mã.

Bảng chân nằm ở [`AGENTS.md`](../AGENTS.md#6-bảng-chân-dùng-chung-cho-mã-sơ-đồ-và-tài-liệu).

## Lệnh Serial

Tốc độ 115200, kiểu xuống dòng Newline. Gõ sai lệnh thì chương trình in danh sách lệnh.

**Nút phòng**

| Lệnh | Việc làm |
| --- | --- |
| `test` | Kiểm tra phần cứng cho Bảng 3.1; còi, LED chạy và tải ngắt 2 giây |
| `log 0` / `log 1` | Tắt / bật dòng `D,` mỗi giây |
| `mo` | Đối chiếu logic mờ với Bảng 2.13 |
| `mo x1 x2 x3` | Tính mức rủi ro z của một bộ số |
| `gia x1 x2 x3 s` | Tạo tín hiệu giả trong s giây, tối đa 600 |
| `nut` | Giống nhấn ngắn nút |
| `nen` | Lấy lại giá trị nền, phòng phải sạch |
| `lora 0` / `lora 1` | Tắt / bật LoRa bằng phần mềm |
| `do n 0` / `do n 1` | Gửi n tin để đo LoRa, không / có phát lại |

**Lệnh `gia` hay dùng**

| Lệnh | Kết quả |
| --- | --- |
| `gia 0 40 0.4 60` | Mức 2 sau khoảng 2–3 giây, tự hạ sau khoảng 90 giây |
| `gia 6 80 0.8 60` | Mức 3 do logic mờ, sau 90 giây chờ nhấn nút |
| `gia 0 0 1.6 10` | Mức 3 do luật ngưỡng, sau 40 giây chờ nhấn nút |

**Gateway**

| Lệnh | Việc làm |
| --- | --- |
| `wifi TEN\|MAT_KHAU` | Lưu và nối Wi-Fi (chỉ 2,4 GHz) |
| `token MA`, `chat SO`, `tele` | Cài Telegram và gửi thử |
| `ap MAT_KHAU` | Đổi mật khẩu mạng của Gateway, 8–20 ký tự, khởi động lại mới có hiệu lực |
| `xem` | Trạng thái các phòng và mạng |
| `test` | Kiểm tra phần cứng cho Bảng 3.1 |
| `do` / `do xoa` | Xem / xóa thống kê gói đo LoRa (mất khi khởi động lại) |
| `log xoa` | Xóa nhật ký CSV |

## Dòng dữ liệu của nút phòng

**Dòng `D`, mỗi giây một dòng**

`D,ms,T,x1,vKhi,nenKhi,x2,vKhoi,nenKhoi,x3,z,tang1,muc,co`

| Cột | Ý nghĩa |
| --- | --- |
| `ms` | Thời gian từ lúc bật, mili giây |
| `T`, `x1` | Nhiệt độ (°C); độ tăng trong 60 giây gần nhất (°C/phút) |
| `vKhi`, `nenKhi`, `x2` | Điện áp AO, điện áp nền (V), độ tăng (%) |
| `vKhoi`, `nenKhoi`, `x3` | Điện áp Vo, điện áp nền (V), độ tăng (V) |
| `z` | Mức rủi ro 0–100. Phòng bình thường khoảng 10 |
| `tang1` | 1 khi luật ngưỡng an toàn đang kích |
| `muc` | 0 An toàn, 1 Theo dõi, 2 Cảnh báo, 3 Nguy hiểm |
| `co` | Cờ trạng thái, xem dưới |

`nenKhi` bằng 0 trong 5 phút đầu vì MQ-2 đang sấy. `nan` nghĩa là cảm biến lỗi.

**Dòng `M`, mỗi lần báo động có ACK:** `M,so_thu_tu,muc,nguong|mo,T_phong_ms,T_trung_tam_ms`

**Dòng `L`, cuối lệnh `do`:** `L,so_tin,phat_lai,co_ACK,phan_tram,so_lan_phat,RSSI_ACK`

## Cờ trạng thái

Các cờ cộng lại với nhau theo hệ 16. Ví dụ `0x23` = `0x20` + `0x02` + `0x01`.

| Cờ | Ý nghĩa | Hướng xử lý |
| --- | --- | --- |
| `0x01` | Mất điện lưới | Đo VN: có điện khoảng 3 V. Chưa nối VN thì cờ này luôn bật |
| `0x02` | MQ-2 đang sấy | Chờ đủ 5 phút |
| `0x04` | Đang tắt tiếng còi | Tự hết sau 2 phút |
| `0x08` | Lỗi DS18B20 | Dây vàng, điện trở 4,7 kΩ |
| `0x10` | Lỗi khí | Đứt dây AO, hoặc AO quá thấp |
| `0x20` | Lỗi khói | Đứt dây Vo, S8050, tụ 220 µF |
| `0x40` | Nền lệch nhiều so với lần trước | Chắc chắn phòng sạch rồi gõ `nen` |
| `0x80` | Luật ngưỡng an toàn đang kích | Đang có nguy hiểm thật, hoặc dây tín hiệu bị hở |

Cảm biến lỗi thì đại lượng đó coi như 0, các cảm biến còn lại vẫn hoạt động.

## Thuật toán

**Tầng 1, luật ngưỡng an toàn:** lên thẳng mức 3 khi có một trong ba điều kiện:

| Điều kiện | Số lần đo liên tiếp |
| --- | --- |
| Nhiệt độ ≥ 57 °C | 2 |
| Điện áp AO ≥ 4,0 V | 3 |
| Khói tăng ≥ 1,5 V so với nền | 4 |

**Tầng 2, logic mờ:** 27 luật Mamdani từ `x1`, `x2`, `x3`. z từ 22, 50, 75 ứng với mức 1, 2, 3.

| Đầu vào | Điểm gãy Thấp / Vừa / Cao trong `CauHinh.h` |
| --- | --- |
| `DIEM_X1`, °C/phút | 0,5 / 2 / 5 |
| `DIEM_X2`, % | 10 / 30 / 60 |
| `DIEM_X3`, V | 0,1 / 0,3 / 0,7 |

- Lấy mức cao hơn của hai tầng.
- Tăng mức sau 3 lần đo liên tiếp. Hạ mức sau 30 giây z thấp hơn ngưỡng 5 đơn vị.
- Mức 3 chỉ thoát khi hết nguy hiểm **và** có người nhấn nút.
- Nền tự trôi chậm (hằng số 30 phút), chỉ khi đang ở mức 0. Nền được lưu trong flash.
- **Chỉ một nguồn (khí hoặc khói) tăng thì dừng ở mức 1.** Đây là chủ ý để giảm báo giả, không phải lỗi. Riêng khói tăng từ 1,5 V vẫn lên mức 3 theo tầng 1.

## Đèn, còi và nút

| Nút phòng | Ý nghĩa |
| --- | --- |
| Xanh sáng đều | An toàn, có liên kết |
| Xanh nháy chậm (0,5 giây) | Mất liên kết Gateway. Tín hiệu này che tín hiệu lỗi cảm biến |
| Xanh nháy nhanh (0,1 giây) | Lỗi cảm biến hoặc lệch nền |
| Đỏ nháy 1 giây / 0,2 giây / sáng đều | Mức 1 / 2 / 3 |
| Đỏ và xanh luân phiên | Chờ nhấn nút xác nhận |

| Gateway | Ý nghĩa |
| --- | --- |
| Xanh nháy | Một phòng mất kết nối, lỗi LoRa hoặc mất điện lưới |
| Đỏ | Theo phòng có mức cao nhất |
| Bíp 3 tiếng ngắn | Vừa có phòng mất kết nối |

Còi: mức 2 ngắt quãng 0,5 giây, mức 3 kêu liên tục. Nhấn nút chỉ tắt tiếng 2 phút. Mức tăng lên thì còi kêu lại ngay. Tải 5 V bị ngắt ở mức 3.

Còi phòng và còi Gateway tắt riêng. Nút trên Gateway và trên web chỉ tắt còi Gateway.

## LoRa

| Thông số | Giá trị |
| --- | --- |
| Tần số, băng thông | 433,92 MHz, 125 kHz |
| SF, CR, sync word | 9, 4/5, 0x12 |
| Công suất | 10 dBm |
| Gói tin / ACK | 20 byte / 8 byte |
| Số lần phát tối đa | 5, mỗi lần chờ ACK 400 ms |
| Nhịp tim | 30–32 giây |
| Báo mất kết nối | Sau 95 giây không có tin |

Nút phòng đang báo động mà chưa có ACK thì gửi lại mỗi 10 giây.

## Web và nhật ký của Gateway

| Địa chỉ | Nội dung |
| --- | --- |
| `/` | Trang giám sát |
| `/api/status` | Trạng thái dạng JSON |
| `/api/log` | Tải nhật ký CSV |
| `/api/silence` | Tắt còi trung tâm (POST, cần tiêu đề `X-Bao-Chay: 1`) |

Cột của tệp CSV: `thoi_gian, giay_tu_khi_bat, phong, loai, so_thu_tu, muc, nhiet_do_C, tang_nhiet_C_phut, khi_phan_tram, khoi_mV, rui_ro, co, rssi_dBm, snr_dB, rssi_ack_dBm, goi_trung`

- `loai`: 1 khởi động, 2 nhịp tim, 3 cảnh báo, 4 gói đo LoRa.
- `thoi_gian` trống khi Gateway chưa có Internet để lấy giờ. Khi đó dùng `giay_tu_khi_bat`.
- Giữ được ít nhất khoảng 6 000 dòng gần nhất, cũ hơn thì bị xóa. Tải về sau mỗi buổi đo.
- Telegram: hàng đợi 20 tin, gửi lỗi thì thử lại sau 5 giây, tăng dần tới 60 giây.

## Trường hợp đặc biệt

### MQ-2 quá thấp

ADC của ESP32 không đọc được dưới khoảng 0,14 V tại chân, tức AO dưới khoảng 0,35 V. Khi đó máy báo lỗi khí `0x10` dù dây đúng.

1. Sấy đủ 48 giờ rồi đo AO bằng đồng hồ. AO thường thay đổi trong thời gian sấy.
2. Vẫn dưới 0,35 V: **đổi chỗ hai điện trở**, thành 10 kΩ phía AO và 15 kΩ xuống GND. Sửa `TI_LE_MQ2` trong `CauHinh.h` từ `0.4f` thành `0.6f`.
3. Đo lại điểm giữa khi đưa bông cồn tới gần, phải dưới 3,1 V.
4. Làm giống nhau cho cả hai phòng, sửa mục 2.3.2 và yêu cầu "≤ 2,0 V" ở Bảng 3.1 của báo cáo.
5. Chương trình `Thu_3_MQ2` cũng phải sửa số chia `0.4` thành `0.6` nếu dùng lại.

Biến trở trên mô-đun chỉ chỉnh chân DO, không làm thay đổi AO.

### Xung LED GP2Y1010 quá dài

Lệnh `test` in độ rộng xung. Mã lấy mẫu ở 0,28 ms rồi mới tắt LED, nên xung dài hơn 0,32 ms chủ yếu do ADC đọc chậm.

- Đến khoảng 360 µs: ghi số thật vào `TIEN_DO.md` và nêu trong báo cáo.
- Dài hơn nữa: báo cho người dùng, xem lại hàm `docKhoi()` trong `CamBien.h`. Không đổi thời điểm lấy mẫu 280 µs.

### Đã lắp UPS mà cần cắm USB

Tắt công tắc **không** ngắt được điện, vì pin vẫn cấp 5 V qua UPS.

1. Tắt công tắc.
2. Tháo dây từ OUT+ của UPS khỏi đường +5V.
3. Cắm USB, nạp mã hoặc xem Serial. Đường +5V lúc này lấy điện từ USB qua chân VIN.
4. Rút USB rồi mới nối lại dây UPS.

Nên dùng giắc cắm hoặc một công tắc thứ hai ở dây OUT+ cho tiện.
