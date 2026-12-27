# 7. Hiệu chuẩn và đo đạc cho Chương 3

Làm sau khi hệ thống đã qua bước 14 của [kịch bản](5_kich_ban_chi_tiet.md). Tên bảng theo quyển báo cáo.

**Ba quy tắc**

1. Chỉ ghi số đo thật. Chưa đo thì để trống, đo thiếu số lần thì ghi số lần thật.
2. Chốt ngưỡng xong ở phần A thì **không đổi nữa** trong phần B và C.
3. Lệnh `gia` chỉ dùng cho Bảng 3.7, 3.8, 3.9. **Không** dùng cho Bảng 3.11 và 3.12.

**Kế hoạch thời gian gợi ý**

| Việc | Thời gian |
| --- | --- |
| Sấy MQ-2 | 48 giờ, chạy song song hai phòng |
| Ghi nền | 24 giờ |
| Bảng 3.2, 3.4 | 1 buổi |
| Bảng 3.7, 3.8, 3.9 | 1–2 buổi |
| Bảng 3.10 | 1 buổi, mỗi vị trí khoảng 35 phút |
| Bảng 3.11, 3.12 | Nhiều buổi: 120 lần thử, mỗi lần còn phải chờ thông gió |
| Bảng 3.13 | 3 lần xả pin cho mỗi chế độ |

Nếu không đủ thời gian cho 120 lần thử, giảm **đều** số lần ở mọi kịch bản và ghi rõ số lần trong báo cáo.

## Chuẩn bị công cụ

Cần Python 3.8 trở lên trên máy tính.

```bash
pip install pyserial
python cong_cu/ghi_log.py COM5 so_lieu/tho/p1_ten_buoi_do.log
```

- **Đóng Serial Monitor** của Arduino IDE trước, vì mỗi lúc chỉ một chương trình dùng được cổng COM.
- Mở cổng có thể làm ESP32 khởi động lại, và MQ-2 phải sấy lại 5 phút. Vì vậy **mở một lần rồi để chạy suốt buổi đo**.
- Đánh dấu từng lần thử: gõ `bd TEN` lúc bắt đầu, `kt` lúc kết thúc.
- Tắt chế độ ngủ của máy tính khi ghi lâu.
- Công cụ tự che mật khẩu mạng của Gateway trong tệp log. Vẫn nên xem lại tệp trước khi đưa lên GitHub.

Kết quả chép vào [`so_lieu/bang_ket_qua.md`](../so_lieu/bang_ket_qua.md), sau đó mới đưa sang báo cáo.

---

## A. Hiệu chuẩn

### A1. DS18B20 – Bảng 3.2

Chỉ nhúng đầu kim loại. Cầm nhiệt kế đối chứng sát đầu dò, khuấy nhẹ nước.

1. Nước đá đang tan: chờ 5 phút, gõ `bd nhiet_nuoc_da`, chờ 40 giây, gõ `kt`. Đọc nhiệt kế đối chứng, gõ `ls doi chung ...`.
2. Nước ở nhiệt độ phòng: `bd nhiet_phong`.
3. Nước ấm **không quá 52 °C**: `bd nhiet_50`. Từ 57 °C là máy báo cháy mức 3.
4. Chạy `python cong_cu/phan_tich.py doan TEP.log`, lấy cột `T tb` (trung bình 30 lần đọc cuối).

Đo cả hai phòng. Sai số quá ±0,5 °C thì xem lại nhiệt kế và cách nhúng trước, sau đó mới bù bằng `BU_NHIET`.

### A2. Nền của MQ-2 và GP2Y1010 – Bảng 3.3

1. Cấp điện cho MQ-2 chạy liên tục 48 giờ, có người trông.
2. Phòng sạch, không nấu ăn, không xịt gì. Gõ `nen` rồi ghi log liên tục 24 giờ.
3. Chạy `python cong_cu/phan_tich.py nen TEP.log`.

Công cụ in đủ 5 dòng của Bảng 3.3 và tự kiểm tra điều kiện "10 % và 0,1 V lớn hơn 3 lần độ lệch chuẩn".

### A3. Chốt ngưỡng – Bảng 3.4

1. Đốt nhang trong khay kim loại, đặt cách cảm biến 1 m, làm 5 lần: `bd dinh_nhang_1m` … `kt`. Thông gió giữa các lần.
2. Chạy lệnh `doan`, xem `x2 max` và `x3 max`.
3. Giữ ngưỡng thiết kế nếu đạt **cả hai** điều kiện của mục 3.3.3:
   - 10 % và 0,1 V lớn hơn 3 lần độ lệch chuẩn của nền (A2).
   - Đỉnh tập Vừa (30 % và 0,3 V) thấp hơn giá trị đo được với nhang ở 1 m.
4. Không đạt thì tính lại từ số liệu. Cách gợi ý:
   - Điểm rời tập Thấp = 3 lần độ lệch chuẩn, làm tròn lên.
   - Đỉnh tập Vừa = khoảng một nửa giá trị trung vị khi thử nhang.
   - Ba số phải tăng dần, và ghi lý do vào Bảng 3.4.
5. Sửa `DIEM_X1/X2/X3` trong `code_chinh/NutPhong/CauHinh.h`, nạp lại **cả hai phòng**, commit với lời nhắn "Chốt ngưỡng".

Đổi ngưỡng thì Bảng 2.13 không còn áp dụng, nên lệnh `mo` sẽ báo lệch. Đó là bình thường; phải tính lại Bảng 2.13 trong báo cáo hoặc ghi rõ bảng đó dùng ngưỡng thiết kế.

---

## B. Thử chức năng

### B1. Kiểm tra từng khối – Bảng 3.1

Dùng lệnh `test` trên từng bộ, cộng với đồng hồ đo: 5 V sau UPS, 3,3 V, điện áp trên tải khi bật.

### B2. Chức năng – Bảng 3.7, mỗi mục 10 lần

| Mục | Cách làm |
| --- | --- |
| Mức 2 ở Phòng 1 | `gia 0 40 0.4 60`. Hai còi kêu ngắt quãng |
| Mức 3 ở Phòng 1 | `gia 6 80 0.8 60`. Hai còi kêu liên tục, tải ngắt |
| Định danh phòng | Kích xen kẽ hai phòng, xem OLED và web |
| Hai phòng cùng lúc | Kích hai phòng cách nhau dưới 5 giây |
| Tắt còi tại phòng | Ở mức 2 nhấn nút. Còi im 2 phút, mức vẫn giữ |
| Tăng mức khi đang tắt còi | `gia 0 40 0.4 60`, nhấn nút, rồi `gia 6 80 0.8 60`. Còi kêu lại |
| Giữ mức 3 | Hết tín hiệu và chờ quá 30 giây vẫn ở mức 3; chỉ thoát sau khi nhấn nút |
| Telegram | Đúng phòng, đúng mức |

Muốn thử "tắt còi 2 phút" đủ thời gian thì dùng tín hiệu dài hơn: `gia 0 40 0.4 200`.

### B3. Tính độc lập – Bảng 3.8, mỗi sự cố 10 lần

Tạo sự cố trước, sau đó mới kích cảnh báo.

| Sự cố | Cách tạo | Phải thấy |
| --- | --- | --- |
| Mất Internet | Rút dây WAN của router | Hai còi vẫn kêu, Telegram gửi bù khi có mạng |
| Mất Wi-Fi | Tắt router | Hai còi vẫn kêu, vào được web qua `BaoChay-XXXX` |
| Mất LoRa | `lora 0`, xong bật lại `lora 1` | Còi phòng kêu, Gateway báo mất kết nối trong 100 giây |
| Gateway tắt | Tắt công tắc **và tháo pin** của Gateway | Còi phòng kêu, LED đỏ theo mức; hết báo động thì xanh nháy |
| Gateway khởi động lại | Nhấn EN khi phòng đang báo | Gateway báo lại đúng phòng trong khoảng 35 giây |
| Mất điện lưới | Tắt công tắc nguồn | Không bộ nào khởi động lại |
| Hỏng cảm biến | Rút **dây vàng** của DS18B20 | Báo lỗi nhiệt; khí và khói vẫn báo động được |

**Không tháo ăng-ten** để tạo lỗi LoRa.

---

## C. Đo các thông số

### C1. Thời gian phản hồi – Bảng 3.9

Nút phòng nối máy tính, Gateway đang chạy và có liên kết. Trong `ghi_log.py` gõ lần lượt, chờ cái trước xong mới gõ cái sau:

```
lap mo 30
lap nguong 30
```

Mỗi lượt khoảng 25–28 phút, còi kêu nhiều lần, nên báo trước cho người xung quanh. Sau đó chạy `phan_tich.py phan-hoi TEP.log`.

- Quay video cả hai bộ vài lần để đối chiếu lúc còi trung tâm kêu.
- Thời gian Telegram: đọc ở Serial của Gateway, dòng `# Telegram: da gui, tre ... ms`.
- Số này là thời gian xử lý từ khi tín hiệu **đạt ngưỡng**, không gồm thời gian khói bay tới cảm biến. Ghi rõ điều đó.

### C2. LoRa – Bảng 3.10

Gateway cắm adapter, đứng yên. Mang nút phòng và máy tính tới từng vị trí.

1. Trên Gateway gõ `log xoa` một lần trước buổi đo.
2. Ở mỗi vị trí, trên nút phòng gõ `do 500 0`, chờ khoảng 17 phút tới khi có dòng `L,...`.
3. Chờ **hơn 1 phút**, gõ `do 500 1`, chờ thêm khoảng 17 phút. Ghi lại dòng `L,...`.
4. Gõ `ls vi tri ...` để ghi vị trí và khoảng cách.
5. Xong các vị trí thì tải `http://192.168.4.1/api/log`, chạy:
   `python cong_cu/phan_tich.py lora nhat_ky_gateway.csv --phong 1 --gui 500`

| Cột trong Bảng 3.10 | Lấy ở |
| --- | --- |
| RSSI, SNR, PDR | Đợt `do 500 0` trong kết quả của công cụ |
| Giao tin sau phát lại | Cột thứ năm của dòng `L` ở đợt `do 500 1` |

Các đợt trong công cụ xếp theo thời gian, đúng thứ tự vị trí đã đi.

### C3. Chống báo giả – Bảng 3.11 và 3.12

Đây là phần quan trọng nhất của đồ án. Phải dùng khói, hơi cồn và nhiệt **thật**.

| Tên dùng với `bd` | Cách tạo | Có cháy mô phỏng |
| --- | --- | --- |
| `hoi_con` | Bông thấm vài giọt cồn, không có lửa gần đó | Không |
| `bui` | Quét phòng, hoặc giũ khăn khô | Không |
| `may_say` | Máy sấy tóc cách 1 m | Không |
| `nau_an` | Nấu ăn cách 2 m | Không |
| `nhang` | Nhang trong khay kim loại, tăng dần | Có, dạng âm ỉ |
| `nhang_say` | Khói nhang dày, máy sấy chỉ thổi vào DS18B20 | Có, dạng phát triển |

**Mỗi lần thử**

1. Chờ ba đại lượng về bình thường ít nhất 5 phút, `muc` bằng 0.
2. Gõ `bd TEN` **đúng lúc** đưa tác nhân vào.
3. Giữ cùng cách làm, cùng khoảng cách, cùng thời gian cho mọi lần (ví dụ 5 phút). Còi kêu vẫn giữ tác nhân tới hết giờ để so sánh công bằng.
4. Gõ `kt`, bỏ tác nhân, thông gió. Đang ở mức 3 thì nhấn nút sau khi hết nguy hiểm.

Xong thì chạy `python cong_cu/phan_tich.py so-sanh so_lieu/tho/p1_*.log`.

Công cụ chạy lại **cả hai phương pháp trên cùng một log**, và tự loại các lần thử không hợp lệ: MQ-2 đang sấy, lỗi cảm biến, có tín hiệu giả, ESP32 khởi động lại, hoặc bắt đầu khi chưa về mức 0. Lần bị loại thì làm lại. Thời điểm báo tính lại có thể lệch 1 giây so với máy thật.

Theo mô phỏng, kịch bản nấu ăn **có thể** bị thuật toán hai tầng báo mức 2. Nếu đo thật cũng vậy thì ghi đúng như thế, đây là hạn chế đã nêu ở mục 3.7.2.

**An toàn:** không dùng cồn khi nhang đang cháy, không hướng máy sấy vào nhang, không xịt gas, có bình chữa cháy, ít nhất hai người, để xa pin.

### C4. Thời gian chạy pin – Bảng 3.13

Tháo cáp USB trong suốt lúc đo.

1. Sạc đầy pin, UPS báo đầy.
2. Tắt công tắc, ghi giờ. Để chạy tới khi tự tắt.
3. Tải nhật ký CSV, chạy `python cong_cu/phan_tich.py pin nhat_ky_gateway.csv`.
4. Lặp lại 3 lần cho mỗi chế độ.

| Chế độ | Cách làm |
| --- | --- |
| Nút phòng, giám sát | Để yên |
| Nút phòng, báo động liên tục | Nhúng đầu dò DS18B20 vào nước khoảng 60–65 °C tới khi lên mức 3, rồi lấy ra và **không nhấn nút**. Mức 3 tự giữ, còi kêu tới khi hết pin |
| Gateway, giám sát | Hai nút phòng cắm điện và gửi tin bình thường. Giờ hết pin là dòng cuối trong CSV trước khi `giay_tu_khi_bat` về 0 |

- Ở mức 3 tải bị ngắt, nên dòng thật thấp hơn Bảng 2.6 (bảng đó tính cả tải).
- Dòng 5 V: đồng hồ mắc nối tiếp ở dây OUT+ của UPS, que đỏ cắm lỗ **10A hoặc 20A**. Đo xong trả que về lỗ VΩ ngay.
- Pin thật khoảng 1800 mAh, nên ước tính là 4,7 giờ (nút phòng), 1,9 giờ (báo động) và 7,2 giờ (Gateway), không phải số cũ trong bảng.
- Mạch bảo vệ sẽ tự ngắt khi pin cạn. Sạc lại ngay sau khi đo.

### C5. Phát hiện sự cố – Bảng 3.14, mỗi loại 10 lần

- **Mất điện lưới:** quay video có cả công tắc và OLED của Gateway, tính thời gian từ lúc gạt công tắc tới lúc màn hình đổi. Chỉ tiêu ≤ 2 giây.
- **Mất kết nối:** tắt nguồn và tháo pin của một nút phòng, bấm giờ tới khi Gateway bíp 3 tiếng. Chỉ tiêu ≤ 100 giây. Kết quả thường trong khoảng 63–96 giây, tùy lúc tắt cách nhịp tim cuối bao lâu.

### C6. Đối chiếu – Bảng 3.15

Chép kết quả từ các bảng trên. Chỉ tiêu không đạt thì ghi **Không đạt**, kèm nguyên nhân và cách khắc phục.
