"""Tính số liệu Chương 3 từ tệp log. Chỉ cần Python 3.8 trở lên, không cần thư viện khác.

    python cong_cu/phan_tich.py nen       p1_nen.log          Bảng 3.3, kiểm tra điều kiện của Bảng 3.4
    python cong_cu/phan_tich.py doan      p1_hieu_chuan.log   Bảng 3.2 và giá trị đỉnh của từng lần thử
    python cong_cu/phan_tich.py phan-hoi  p1_phan_hoi.log     Bảng 3.9
    python cong_cu/phan_tich.py lora      nhat_ky.csv --phong 1 --gui 500      Bảng 3.10
    python cong_cu/phan_tich.py so-sanh   p1_*.log p2_*.log   Bảng 3.11 và 3.12
    python cong_cu/phan_tich.py pin       nhat_ky.csv         Bảng 3.13

.log là tệp do ghi_log.py tạo; .csv là nhật ký tải từ http://192.168.4.1/api/log
"""
import argparse
import csv
import glob
import re
import statistics as tk
import sys

from thuat_toan import chay_hai_tang, chay_nguong_don, doc_cau_hinh

COT_D = ["ms", "T", "x1", "vKhi", "nenKhi", "x2", "vKhoi", "nenKhoi", "x3", "z", "tang1", "muc", "co"]
CO = {0x02: "MQ-2 đang sấy", 0x08: "lỗi nhiệt", 0x10: "lỗi khí", 0x20: "lỗi khói", 0x40: "lệch nền"}

# Bảng 3.11: mã kịch bản dùng với lệnh "bd", tên, có cháy mô phỏng hay không
KICH_BAN = {"hoi_con": ("Hơi cồn, không khói", False), "bui": ("Bụi khi quét phòng", False),
            "may_say": ("Máy sấy tóc cách 1 m", False), "nau_an": ("Nấu ăn cách 2 m", False),
            "nhang": ("Khói nhang tăng dần, không có nhiệt", True),
            "nhang_say": ("Khói nhang dày và máy sấy", True)}


def so(v, n=2):
    return "-" if v is None else f"{v:.{n}f}".replace(".", ",")


def sd(v):
    return tk.stdev(v) if len(v) > 1 else 0.0


def cac_tep(ds):
    kq = [t for m in ds for t in (sorted(glob.glob(m)) or [m])]
    return list(dict.fromkeys(kq))


def tach_d(chuoi):
    o = chuoi.split(",")
    if len(o) != len(COT_D):
        return None
    try:
        d = {k: (int(v, 16) if k == "co" else float(v)) for k, v in zip(COT_D, o)}
    except ValueError:                            # dòng bị cắt dở
        return None
    for k in ("T", "vKhi", "vKhoi"):
        if d[k] != d[k]:                          # nan: cảm biến lỗi
            d[k] = None
    return d


def doc_log(ds_tep):
    """Trả về các mục (loại, nội dung, tệp) theo thứ tự: D, M, L, BD, KT, GIA, RESET, MOTEP."""
    for tep in cac_tep(ds_tep):
        yield "MOTEP", None, tep
        with open(tep, encoding="utf-8", errors="replace") as f:
            for dong in f:
                m = re.search(r"(?:^|[;\s])([DML]),([^\s]+)\s*$", dong)
                if m:
                    nd = tach_d(m.group(2)) if m.group(1) == "D" else m.group(2).split(",")
                    if nd:
                        yield m.group(1), nd, tep
                elif "# THU bat_dau " in dong:
                    yield "BD", dong.split("# THU bat_dau ")[1].strip(), tep
                elif "# THU ket_thuc" in dong:
                    yield "KT", None, tep
                elif "# TIN HIEU GIA" in dong:
                    yield "GIA", None, tep
                elif "- khoi dong, ly do reset" in dong:
                    yield "RESET", None, tep


def cac_doan(ds_tep):
    kq, nay = [], None
    for loai, nd, tep in doc_log(ds_tep):
        if loai in ("BD", "KT", "MOTEP"):
            nay = None
        if loai == "BD":
            nay = {"ten": nd, "tep": tep, "mau": [], "gia": False, "reset": False}
            kq.append(nay)
        elif nay and loai == "D":
            nay["mau"].append(nd)
        elif nay and loai == "GIA":
            nay["gia"] = True
        elif nay and loai == "RESET":
            nay["reset"] = True
    return kq


# ---------------------------------------------------------------- Bảng 3.3
def nen(a):
    ch = doc_cau_hinh()
    moi = [d for l, d, _ in doc_log(a.tep) if l == "D"]
    sach = [d for d in moi if not d["co"] & 0x7A and d["muc"] == 0 and d["nenKhi"] > 0 and d["nenKhoi"] > 0]
    print(f"Tổng {len(moi)} dòng D, dùng {len(sach)} dòng ({so(len(sach) / 3600, 1)} giờ).")
    print("Đã bỏ các dòng đang sấy, lỗi cảm biến, lệch nền hoặc có cảnh báo.")
    bao = sum(d["muc"] > 0 and not d["co"] & 0x7A for d in moi)
    if bao:
        print(f"CHÚ Ý: có {bao} giây ở mức 1 trở lên trong lúc ghi nền. Tìm nguyên nhân trước khi dùng số liệu này.")
    if len(sach) < 2:
        sys.exit("Không đủ dữ liệu.")
    if len(sach) < 23 * 3600:
        print("CHÚ Ý: báo cáo yêu cầu ghi 24 giờ. Ghi rõ thời gian thật nếu dùng số này.")
    khi, khoi = [d["vKhi"] for d in sach], [d["vKhoi"] for d in sach]
    s2, s3 = sd(khi) / tk.mean(khi) * 100, sd(khoi)
    print(f"\nBảng 3.3\n  MQ-2, điện áp nền trung bình       {so(tk.mean(khi), 3)} V")
    print(f"  MQ-2, độ lệch chuẩn                {so(s2)} % so với nền")
    print(f"  GP2Y1010, điện áp nền trung bình   {so(tk.mean(khoi), 3)} V")
    print(f"  GP2Y1010, độ lệch chuẩn            {so(s3, 3)} V")
    print(f"  Tốc độ tăng nhiệt lớn nhất         {so(max(d['x1'] for d in sach))} °C/phút")
    print(f"\nLớn nhất trong lúc ghi: khí +{so(max(d['x2'] for d in sach), 1)} %, khói +{so(max(d['x3'] for d in sach), 3)} V, "
          f"z = {so(max(d['z'] for d in sach), 1)}")
    print("\nĐiều kiện 1 của mục 3.3.3: điểm rời tập Thấp phải lớn hơn 3 lần độ lệch chuẩn")
    for ten, d0, s, dv in (("khí", ch["x2"][0], s2, "%"), ("khói", ch["x3"][0], s3, "V")):
        print(f"  {ten}: {so(d0)} {dv} so với {so(3 * s, 3)} {dv}  -> {'đạt' if d0 > 3 * s else 'KHÔNG ĐẠT, cần đặt lại ngưỡng'}")


# ---------------------------------------------------------------- Bảng 3.2, 3.4
def doan(a):
    print("Giá trị của từng lần thử (T trung bình lấy 30 lần đọc cuối)\n")
    print(f"{'Tên':<16}{'Số giây':>8}{'T tb':>8}{'x1 max':>8}{'x2 max':>8}{'x3 max':>8}{'z max':>7}{'Mức':>5}  Ghi chú")
    for d in cac_doan(a.tep):
        m = d["mau"]
        if not m:
            print(f"{d['ten']:<16}  không có dòng D nào (đã gõ log 1 chưa?)")
            continue
        T = [x["T"] for x in m if x["T"] is not None][-30:]
        co = 0
        for x in m:
            co |= x["co"]
        gc = [t for b, t in CO.items() if co & b] + (["có tín hiệu giả"] if d["gia"] else [])
        print(f"{d['ten']:<16}{len(m):>8}{so(tk.mean(T) if T else None):>8}" +
              "".join(f"{so(max(x[k] for x in m), n):>8}" for k, n in (("x1", 2), ("x2", 1), ("x3", 3))) +
              f"{so(max(x['z'] for x in m), 1):>7}{int(max(x['muc'] for x in m)):>5}  {', '.join(gc)}")


# ---------------------------------------------------------------- Bảng 3.9
def phan_hoi(a):
    m = [d for l, d, _ in doc_log(a.tep) if l == "M" and len(d) == 5]
    nhom = [("Còi phòng, do luật ngưỡng", [int(d[3]) / 1000 for d in m if d[2] == "nguong"], 5),
            ("Còi phòng, do logic mờ", [int(d[3]) / 1000 for d in m if d[2] == "mo"], 5),
            ("Tin tới trung tâm", [int(d[4]) / 1000 for d in m], 10)]
    print(f"{'Bảng 3.9 (giây)':<28}{'Số lần':>7}{'TB':>8}{'Độ lệch':>9}{'Lớn nhất':>10}{'Chỉ tiêu':>10}  Kết luận")
    for ten, v, ct in nhom:
        if not v:
            print(f"{ten:<28}{0:>7}  chưa có số liệu")
            continue
        kl = ("đạt" if max(v) <= ct else "KHÔNG ĐẠT") + ("" if len(v) >= 30 else f", mới {len(v)}/30 lần")
        print(f"{ten:<28}{len(v):>7}{so(tk.mean(v)):>8}{so(sd(v)):>9}{so(max(v)):>10}{'≤ ' + str(ct):>10}  {kl}")


# ---------------------------------------------------------------- Bảng 3.10, 3.13
def doc_csv(ds_tep, phong):
    for tep in cac_tep(ds_tep):
        with open(tep, encoding="utf-8-sig", newline="") as f:
            for r in csv.DictReader(f):
                try:
                    if int(r["phong"]) == phong:
                        yield {"gio": r["thoi_gian"], "s": float(r["giay_tu_khi_bat"]), "loai": int(r["loai"]),
                               "stt": int(r["so_thu_tu"]), "co": int(r["co"], 16), "rssi": int(r["rssi_dBm"]),
                               "snr": float(r["snr_dB"]), "trung": r["goi_trung"] == "1"}
                except (KeyError, ValueError, TypeError):
                    continue


def lora(a):
    dot = []
    for r in doc_csv(a.tep, a.phong):
        if r["loai"] != 4:
            continue
        if not dot or not 0 <= r["s"] - dot[-1][-1]["s"] <= a.nghi:
            dot.append([])
        dot[-1].append(r)
    if not dot:
        sys.exit(f"Không có gói đo nào của phòng {a.phong}. Đã gõ 'do {a.gui} 0' ở nút phòng chưa?")
    print(f"Phòng {a.phong}, mỗi đợt gửi {a.gui} tin. Hai đợt cách nhau trên {a.nghi} giây.\n")
    print(f"{'Đợt':<5}{'Bắt đầu':<21}{'Nhận':>6}{'Tỉ lệ %':>9}{'±95 %':>7}{'RSSI':>8}{'SNR':>7}{'Gói trùng':>11}")
    for i, d in enumerate(dot, 1):
        n = len({r["stt"] for r in d})
        p = min(n / a.gui, 1)
        print(f"{i:<5}{d[0]['gio'] or str(d[0]['s']) + ' s':<21}{n:>6}{so(100 * p):>9}{so(196 * (p * (1 - p) / a.gui) ** 0.5, 1):>7}"
              f"{so(tk.mean(r['rssi'] for r in d), 1):>8}{so(tk.mean(r['snr'] for r in d), 1):>7}{sum(r['trung'] for r in d):>11}")
    print("\nĐợt 'do n 0' (không phát lại): cột Tỉ lệ là PDR.")
    print("Đợt 'do n 1' (có phát lại): lấy tỉ lệ giao tin ở dòng L của nút phòng.")
    print("Một đợt bị tách làm hai nếu mất sóng lâu. Khi đó tăng --nghi.")


def pin(a):
    for ph in (1, 2):
        khoang = []
        for r in doc_csv(a.tep, ph):
            if r["co"] & 1:
                if not khoang or khoang[-1]["xong"] or r["s"] < khoang[-1]["cuoi"]["s"]:
                    khoang.append({"dau": r, "cuoi": r, "xong": False})
                khoang[-1]["cuoi"] = r
            elif khoang and not khoang[-1]["xong"]:
                khoang[-1]["xong"] = True
        print(f"Phòng {ph}: {len(khoang)} lần chạy bằng pin")
        for i, k in enumerate(khoang, 1):
            g = k["cuoi"]["s"] - k["dau"]["s"]
            print(f"  {i}. từ {k['dau']['gio'] or k['dau']['s']}: {so(g / 3600)} giờ"
                  + (", có điện lại nên CHƯA phải thời gian hết pin" if k["xong"] else ", tới gói cuối cùng"))
    print("Gateway không ghi trạng thái pin của chính nó: ghi tay giờ tắt công tắc, giờ hết pin là dòng cuối trước khi giay_tu_khi_bat về 0.")


# ---------------------------------------------------------------- Bảng 3.11, 3.12
def so_sanh(a):
    ch = doc_cau_hinh()
    print(f"Ngưỡng đang dùng (CauHinh.h): x1 {ch['x1']}, x2 {ch['x2']}, x3 {ch['x3']}\n")
    kq, loai_bo, lech = {k: [] for k in KICH_BAN}, [], 0
    for d in cac_doan(a.tep):
        m, ly_do = d["mau"], []
        if d["ten"] not in KICH_BAN:
            continue
        if len(m) < 5:
            ly_do.append("quá ít dữ liệu")
        else:
            co = 0
            for x in m:
                co |= x["co"]
            ly_do += [t for b, t in CO.items() if co & b]
            if m[0]["muc"] > 0:
                ly_do.append("bắt đầu khi chưa về mức 0")
        if d["gia"]:
            ly_do.append("dùng tín hiệu giả")
        if d["reset"]:
            ly_do.append("ESP32 khởi động lại giữa chừng")
        if ly_do:
            loai_bo.append(f"{d['ten']} ({d['tep']}): {', '.join(ly_do)}")
            continue
        hai, don = chay_hai_tang(m, ch), chay_nguong_don(m)
        lech += sum(abs(z - x["z"]) > 1.0 for (z, _), x in zip(hai, m))

        def tre(co_bao):
            return next(((x["ms"] - m[0]["ms"]) / 1000 for x, b in zip(m, co_bao) if b), None)

        kq[d["ten"]].append((tre(don), tre([muc >= 2 for _, muc in hai])))

    print(f"Bảng 3.11{'':<30}{'Số lần':>7}{'Có cháy':>9}{'Ngưỡng đơn':>12}{'Hai tầng':>10}")
    for k, (ten, chay) in KICH_BAN.items():
        v = kq[k]
        print(f"{ten:<39}{len(v):>7}{'Có' if chay else 'Không':>9}{sum(x[0] is not None for x in v):>12}{sum(x[1] is not None for x in v):>10}")

    print(f"\nBảng 3.12{'':<41}{'Ngưỡng đơn':>12}{'Hai tầng':>10}")
    for ten, chay in (("Tỉ lệ báo giả (%)", False), ("Tỉ lệ phát hiện (%)", True)):
        v = [x for k in kq if KICH_BAN[k][1] == chay for x in kq[k]]
        o = [so(100 * sum(x[i] is not None for x in v) / len(v), 1) if v else "-" for i in (0, 1)]
        print(f"{ten + f', {len(v)} lần thử':<50}{o[0]:>12}{o[1]:>10}")
    t = [[x[i] for k in kq if KICH_BAN[k][1] for x in kq[k] if x[i] is not None] for i in (0, 1)]
    print(f"{'Thời gian báo trung vị khi có cháy (s)':<50}" + "".join(f"{so(tk.median(v), 0) if v else '-':>{w}}" for v, w in zip(t, (12, 10))))

    if loai_bo:
        print(f"\nĐÃ LOẠI {len(loai_bo)} lần thử không hợp lệ, cần làm lại:")
        for s in loai_bo:
            print("  -", s)
    if lech:
        print(f"\nCHÚ Ý: {lech} dòng có z tính lại lệch quá 1 so với ESP32. Ngưỡng trong CauHinh.h có thể khác ngưỡng lúc đo.")
    if any(0 < len(v) < 20 for v in kq.values()):
        print("\nBáo cáo yêu cầu 20 lần mỗi kịch bản. Chưa đủ thì ghi rõ số lần thật.")


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="viec", required=True)
    for ten, ham in (("nen", nen), ("doan", doan), ("phan-hoi", phan_hoi), ("lora", lora), ("so-sanh", so_sanh), ("pin", pin)):
        q = sub.add_parser(ten)
        q.add_argument("tep", nargs="+")
        q.set_defaults(ham=ham)
        if ten == "lora":
            q.add_argument("--phong", type=int, default=1)
            q.add_argument("--gui", type=int, default=500, help="số tin đã gửi ở lệnh do")
            q.add_argument("--nghi", type=float, default=60, help="số giây không có gói thì coi là đợt mới")
    a = p.parse_args()
    try:
        a.ham(a)
    except FileNotFoundError as e:
        sys.exit(f"Không thấy tệp: {e.filename}")


if __name__ == "__main__":
    main()
