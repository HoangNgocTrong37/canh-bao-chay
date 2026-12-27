"""Ghi dữ liệu Serial của ESP32 ra tệp, kèm giờ máy tính. Cần: pip install pyserial

    python cong_cu/ghi_log.py COM5 so_lieu/tho/p1_nen.log

Trong lúc chạy, gõ rồi nhấn Enter:
    bd TEN      bắt đầu một lần thử, ví dụ: bd hoi_con
    kt          kết thúc lần thử
    ls TEXT     ghi chú vào tệp
    lap mo 30       tự kích mức 2 đủ 30 lần để đo thời gian phản hồi (khoảng 25 phút)
    lap nguong 30   giống trên, kích bằng luật ngưỡng (khoảng 28 phút)
    dunglap     dừng việc tự lặp
    thoat       dừng ghi
    lệnh khác   gửi thẳng cho ESP32, ví dụ: gia 0 40 0.4 60
"""
import argparse
import datetime
import re
import sys
import threading

# Bảng 3.9: (giây chờ, lệnh). Mức 2 tự hạ sau khoảng 40 s; mức 3 phải có lệnh nut mới thoát.
LAP = {"mo": [(0, "gia 0 40 0.4 10"), (50, None)],
       "nguong": [(0, "gia 0 0 1.6 10"), (48, "nut"), (7, None)]}

KHONG_GHI = ("wifi", "token", "chat", "ap")      # lệnh có thông tin riêng: gửi đi nhưng không ghi ra tệp


def che(s):
    return re.sub(r"(mat khau )(?!xem)[^,\s]+", r"\1********", s)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("cong", help="cổng Serial, ví dụ COM5")
    p.add_argument("tep", help="tệp để ghi, ghi nối tiếp nếu đã có")
    p.add_argument("--an-dong-D", action="store_true", help="không hiện dòng D trên màn hình, vẫn ghi vào tệp")
    a = p.parse_args()
    try:
        import serial
    except ImportError:
        sys.exit("Chưa có pyserial. Chạy: pip install pyserial")

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.cong, 115200, 0.5
    s.dtr = s.rts = False                         # tránh làm ESP32 khởi động lại khi mở cổng
    try:
        s.open()
    except serial.SerialException as e:
        sys.exit(f"Không mở được {a.cong}: {e}\nĐóng Serial Monitor của Arduino IDE rồi thử lại.")

    khoa, dung = threading.Lock(), threading.Event()
    f = open(a.tep, "a", encoding="utf-8", newline="\n")

    def ghi(noi_dung):
        with khoa:
            f.write(datetime.datetime.now().isoformat(timespec="milliseconds") + ";" + noi_dung + "\n")
            f.flush()

    def doc():
        while not dung.is_set():
            try:
                d = s.readline()
            except (serial.SerialException, OSError, TypeError):
                if not dung.is_set():
                    print("Mất kết nối với cổng Serial, dừng ghi. Gõ thoat để đóng tệp.")
                    dung.set()
                return
            d = che(d.decode("utf-8", "replace").rstrip("\r\n"))
            if d:
                ghi(d)
                if not (a.an_dong_D and d.startswith("D,")):
                    print(d)

    dung_lap = threading.Event()

    def lap(kieu, n):
        for i in range(1, n + 1):
            print(f"--- Kích {kieu}, lần {i}/{n}")
            for cho, lenh in LAP[kieu]:
                if dung_lap.wait(cho) or dung.is_set():
                    print("--- Đã dừng lặp")
                    return
                if lenh:
                    ghi("# GUI LENH " + lenh)
                    s.write((lenh + "\n").encode())
        print("--- Lặp xong")

    luong = None
    ghi("# BAT DAU GHI")
    threading.Thread(target=doc, daemon=True).start()
    print(f"Đang ghi vào {a.tep}. Gõ: bd TEN | kt | ls GHI_CHU | thoat | lệnh của ESP32")
    try:
        for dong in sys.stdin:
            dong = dong.strip()
            if dong == "thoat" or dung.is_set():
                break
            if not dong:
                continue
            tu = dong.split(maxsplit=1)
            if tu[0] == "bd" and len(tu) == 2:
                ten = re.sub(r"\W+", "_", tu[1]).lower()
                ghi("# THU bat_dau " + ten)
                print("--- Bắt đầu lần thử:", ten)
            elif dong == "kt":
                ghi("# THU ket_thuc")
                print("--- Kết thúc lần thử")
            elif tu[0] == "lap" and len(tu) == 2:
                o = tu[1].split()
                if o[0] not in LAP or len(o) != 2 or not o[1].isdigit():
                    print("Đúng dạng: lap mo 30   hoặc   lap nguong 30")
                elif luong and luong.is_alive():
                    print("Đang lặp rồi. Gõ dunglap để dừng.")
                else:
                    dung_lap.clear()
                    luong = threading.Thread(target=lap, args=(o[0], int(o[1])), daemon=True)
                    luong.start()
            elif dong == "dunglap":
                dung_lap.set()
            elif tu[0] == "ls":
                ghi("# GHI CHU " + (tu[1] if len(tu) > 1 else ""))
            else:
                ghi("# GUI LENH " + (tu[0] + " ********" if tu[0] in KHONG_GHI else dong))
                s.write((dong + "\n").encode("utf-8"))
    except KeyboardInterrupt:
        pass
    dung.set()
    dung_lap.set()
    s.close()
    ghi("# DUNG GHI")
    f.close()
    print("Đã lưu", a.tep)


if __name__ == "__main__":
    main()
