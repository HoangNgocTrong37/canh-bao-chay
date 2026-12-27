"""Bản Python của thuật toán trong code_chinh/NutPhong/ThuatToan.h, dùng để chạy lại trên tệp log.

Ngưỡng được đọc thẳng từ CauHinh.h nên luôn giống ngưỡng đang nạp cho ESP32.
"""
import re
from pathlib import Path

CAU_HINH = Path(__file__).resolve().parent.parent / "code_chinh" / "NutPhong" / "CauHinh.h"

LUAT = [[[0, 1, 1], [1, 2, 2], [1, 2, 3]],
        [[1, 2, 2], [2, 2, 3], [2, 3, 3]],
        [[1, 2, 3], [2, 3, 3], [3, 3, 3]]]
TAP_RA = [(0, 0, 30), (15, 35, 55), (45, 62, 80), (70, 100, 100)]


def doc_cau_hinh(tep=CAU_HINH):
    s = Path(tep).read_text(encoding="utf-8")

    def day(ten):
        m = re.search(ten + r"\[\d\]\s*=\s*\{([^}]*)\}", s)
        return [float(v.strip().rstrip("f")) for v in m.group(1).split(",")]

    def so(ten):
        return float(re.search(ten + r"\s*=\s*([\d.]+)", s).group(1))

    return {"x1": day("DIEM_X1"), "x2": day("DIEM_X2"), "x3": day("DIEM_X3"), "z": day("NGUONG_Z"),
            "T": so("T_NGUY_HIEM"), "vKhi": so("V_KHI_NGUY_HIEM"), "vKhoi": so("V_KHOI_NGUY_HIEM"),
            "len": int(so("XAC_NHAN_LEN"))}


def _kep(v):
    return 0.0 if v < 0 else 1.0 if v > 1 else v


def _mo_hoa(x, d):
    vua, cao = _kep((x - d[0]) / (d[1] - d[0])), _kep((x - d[1]) / (d[2] - d[1]))
    return 1 - vua, min(vua, 1 - cao), cao


def _tam_giac(z, t):
    trai = 1 if t[0] == t[1] else (z - t[0]) / (t[1] - t[0])
    phai = 1 if t[1] == t[2] else (t[2] - z) / (t[2] - t[1])
    return _kep(min(trai, phai))


_LUOI = [[_tam_giac(i * 0.1, t) for i in range(1001)] for t in TAP_RA]


def suy_luan_mo(x1, x2, x3, ch):
    a, b, c = _mo_hoa(x1, ch["x1"]), _mo_hoa(x2, ch["x2"]), _mo_hoa(x3, ch["x3"])
    kich = [0.0] * 4
    for i in range(3):
        for j in range(3):
            for k in range(3):
                r = LUAT[i][j][k]
                kich[r] = max(kich[r], min(a[i], b[j], c[k]))
    dung = [(kich[r], _LUOI[r]) for r in range(4) if kich[r] > 0]
    tu = mau = 0.0
    for i in range(1001):
        g = max(min(k, l[i]) for k, l in dung)
        tu += g * i * 0.1
        mau += g
    return tu / mau if mau else 0.0


def chay_hai_tang(mau, ch):
    """mau: danh sách dict T, x1, x2, x3, vKhi (None nếu lỗi). Trả về (z, mức yêu cầu) của từng giây.

    Mức yêu cầu là mức mà hai tầng đòi ở giây đó, chưa xét quy tắc hạ mức và nút xác nhận.
    Lần báo cháy đầu tiên của một lần thử không phụ thuộc hai quy tắc này.
    """
    n1, n2, kq = [0, 0, 0], [0, 0, 0, 0], []
    for m in mau:
        dk = [m["T"] is not None and m["T"] >= ch["T"],
              m["vKhi"] is not None and m["vKhi"] >= ch["vKhi"], m["x3"] >= ch["vKhoi"]]
        n1 = [n + 1 if d else 0 for n, d in zip(n1, dk)]
        tang1 = any(n >= can for n, can in zip(n1, (2, 3, 4)))
        z = suy_luan_mo(m["x1"], m["x2"], m["x3"], ch)
        muc = 0
        for i in (1, 2, 3):
            n2[i] = n2[i] + 1 if z >= ch["z"][i] else 0
            if n2[i] >= ch["len"]:
                muc = i
        kq.append((z, 3 if tang1 else muc))
    return kq


def chay_nguong_don(mau):
    """Mốc so sánh ở mục 3.4.1: T ≥ 57 °C, hoặc khí ≥ 60 %, hoặc khói ≥ 0,7 V, xác nhận 3 s."""
    n, kq = 0, []
    for m in mau:
        n = n + 1 if (m["T"] is not None and m["T"] >= 57) or m["x2"] >= 60 or m["x3"] >= 0.7 else 0
        kq.append(n >= 3)
    return kq
