/*
  NutPhong.ino - Nút phòng của hệ thống cảnh báo cháy sớm đa cảm biến LoRa
  Bo mạch : ESP32 DevKit 30 chân (chọn "ESP32 Dev Module")
  Thư viện: RadioLib, OneWire, DallasTemperature

  NHỚ SỬA MA_NUT trong CauHinh.h: Phòng 1 để 1, Phòng 2 để 2.

  Ba tác vụ (Bảng 2.14), đều chạy trên lõi 1:
    tacVuDo   (ưu tiên 5) đọc cảm biến, đánh giá hai tầng, điều khiển còi và tải
    tacVuLoRa (ưu tiên 3) gửi tin, chờ ACK, phát lại
    loop()    (ưu tiên 1) nút nhấn, LED, lệnh từ Serial Monitor
  Còi tại phòng không phụ thuộc LoRa hay Gateway.
*/
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "BaoDong.h"
#include "CamBien.h"
#include "CauHinh.h"
#include "GiaoThuc.h"
#include "GuiTin.h"
#include "SongLoRa.h"
#include "ThuatToan.h"

// ------------------------------------------------------------ Dữ liệu trao đổi giữa các tác vụ
enum LoaiLenh : uint8_t { LENH_NHAN_NUT, LENH_TU_KIEM_TRA, LENH_LAY_NEN, LENH_GIA, LENH_PHAN_CUNG };
struct Lenh { LoaiLenh loai; float x1, x2, x3; uint16_t giay; };

struct YeuCauGui {                        // tác vụ đo báo cho tác vụ LoRa: cần gửi ngay
  uint8_t muc;
  bool tangMuc;                           // true: mức vừa tăng, false: chỉ đổi trạng thái
  bool coMoc, doTang1;
  uint32_t t0, t1;                        // mốc đo thời gian phản hồi (mục 3.6.1)
};
struct YeuCauDo { uint16_t soTin; bool phatLai; };

QueueHandle_t hangLenh;                   // giao diện -> đo
QueueHandle_t hangGui;                    // đo -> LoRa
QueueHandle_t hopTrangThai;               // đo -> LoRa, luôn giữ trạng thái mới nhất
QueueHandle_t hangDo;                     // giao diện -> LoRa: đo chất lượng đường truyền

volatile uint8_t mucHienTai = 0;
volatile bool choXacNhan = false, dangTuKiemTra = false, coLoiCamBien = false;
volatile bool loiLienKet = true, loraBat = true, inLog = true;
volatile int chipLoRa = -1;

CamBien camBien;

const char *TEN_MUC[4] = {"An toan", "Theo doi", "CANH BAO", "NGUY HIEM"};

// ------------------------------------------------------------ Tác vụ 1: đo và cảnh báo
void luuNen(const DanhGia &d) {
  Preferences p;
  p.begin("nutphong", false);
  p.putFloat("nenKhi", d.nenKhi);
  p.putFloat("nenKhoi", d.nenKhoi);
  p.end();
}

void tacVuDo(void *) {
  static DanhGia danhGia;
  static BoCoi coi;
  static DoNguonLuoi nguon;
  float daLuuKhi, daLuuKhoi;
  {
    Preferences p;
    p.begin("nutphong", true);
    daLuuKhi = p.getFloat("nenKhi", 0);
    daLuuKhoi = p.getFloat("nenKhoi", 0);
    p.end();
  }
  danhGia.datNenLuu(daLuuKhi, daLuuKhoi);

  uint32_t tLuu = millis(), tKiemTra = 0, tGuiCo = 0;
  uint8_t coCu = 0xFF;
  TickType_t moc = xTaskGetTickCount();
  esp_task_wdt_add(NULL);

  for (;;) {
    esp_task_wdt_reset();
    // 1. Đo và đánh giá
    const MauDo m = camBien.doMotChuKy();
    static bool sayXong = false;
    if (m.ms >= SAY_MQ2_MS) sayXong = true;
    const KetQua kq = danhGia.capNhat(m, sayXong);

    // 2. Còi và tải: cập nhật TRƯỚC khi gửi LoRa
    coi.datMuc(kq.muc);
    if (kq.muc >= 2) dangTuKiemTra = false;
    digitalWrite(CHAN_COI, coi.keu(millis()) || dangTuKiemTra);
    digitalWrite(CHAN_TAI, kq.muc < 3 && !dangTuKiemTra);
    const uint32_t t1 = millis();
    mucHienTai = kq.muc;
    choXacNhan = kq.choXacNhan;

    // 3. Trạng thái mới nhất cho tác vụ LoRa
    uint8_t co = 0;
    if (nguon.matDien()) co |= CO_MAT_DIEN;
    if (!sayXong) co |= CO_DANG_SAY;
    if (coi.dangTat(millis())) co |= CO_TAT_COI;
    if (isnan(m.nhietDo)) co |= CO_LOI_NHIET;
    if (isnan(m.vKhi)) co |= CO_LOI_KHI;
    if (isnan(m.vKhoi)) co |= CO_LOI_KHOI;
    if (danhGia.lechNen) co |= CO_LECH_NEN;
    if (kq.tang1) co |= CO_TANG_1;
    coLoiCamBien = co & (CO_LOI_NHIET | CO_LOI_KHI | CO_LOI_KHOI | CO_LECH_NEN);

    GoiTin g;
    g.muc = kq.muc;
    g.co = co;
    g.nhietDo = m.nhietDo;
    g.tocDo = kq.x1;
    g.khi = (uint16_t)lamTronKep(kq.x2, 0, 65535);
    g.khoi = (uint16_t)lamTronKep(kq.x3 * 1000, 0, 65535);
    g.ruiRo = (uint8_t)lamTronKep(kq.z, 0, 100);
    xQueueOverwrite(hopTrangThai, &g);

    static uint8_t mucCu = 0;
    const uint8_t coDoi = (co ^ coCu) & ~CO_TANG_1;
    if (kq.muc != mucCu) {
      YeuCauGui y{kq.muc, kq.muc > mucCu, kq.tangMuc && kq.muc >= 2, kq.doTang1, kq.t0, t1};
      xQueueSend(hangGui, &y, 0);
      if (kq.tangMuc)
        Serial.printf("# TANG MUC %u -> %u (%s), do %s, con coi sau %lu ms\n", mucCu, kq.muc, TEN_MUC[kq.muc],
                      kq.doTang1 ? "luat nguong" : "logic mo", (unsigned long)(t1 - kq.t0));
      else Serial.printf("# HA MUC %u -> %u (%s)\n", mucCu, kq.muc, TEN_MUC[kq.muc]);
      mucCu = kq.muc;
      coCu = co;
    } else if (coDoi && millis() - tGuiCo >= 2000) {         // đổi trạng thái: gửi ngay, tối đa 2 s một lần
      YeuCauGui y{kq.muc, false, false, false, 0, 0};
      xQueueSend(hangGui, &y, 0);
      tGuiCo = millis();
      coCu = co;
    }

    // 4. Log CSV mỗi giây cho mục 3.3 và 3.6.3
    if (inLog)
      Serial.printf("D,%lu,%.2f,%.2f,%.3f,%.3f,%.1f,%.3f,%.3f,%.3f,%.1f,%d,%u,0x%02X\n", (unsigned long)m.ms, m.nhietDo,
                    kq.x1, m.vKhi, danhGia.nenKhi, kq.x2, m.vKhoi, danhGia.nenKhoi, kq.x3, kq.z, kq.tang1, kq.muc, co);

    // 5. Lưu nền vào flash: lần đầu khi có đủ hai nền, sau đó tối đa 6 giờ một lần
    if (kq.muc == 0 && !danhGia.lechNen && danhGia.nenKhi > 0 && danhGia.nenKhoi > 0) {
      const bool doiNhieu = fabsf(danhGia.nenKhi - daLuuKhi) > 0.02f * danhGia.nenKhi || fabsf(danhGia.nenKhoi - daLuuKhoi) > 0.02f;
      if (doiNhieu && (daLuuKhi <= 0 || daLuuKhoi <= 0 || millis() - tLuu > 6UL * 3600 * 1000)) {
        luuNen(danhGia);
        daLuuKhi = danhGia.nenKhi;
        daLuuKhoi = danhGia.nenKhoi;
        tLuu = millis();
        Serial.printf("# Da luu nen: khi %.3f V, khoi %.3f V\n", daLuuKhi, daLuuKhoi);
      }
    }

    // 6. Phần còn lại của giây: nhịp còi, nguồn lưới, lệnh từ nút nhấn
    const TickType_t hetChuKy = moc + pdMS_TO_TICKS(1000);
    while ((int32_t)(hetChuKy - xTaskGetTickCount()) > 0) {
      const uint32_t now = millis();
      Lenh l;
      while (xQueueReceive(hangLenh, &l, 0) == pdTRUE) {
        switch (l.loai) {
          case LENH_NHAN_NUT:
            if (danhGia.xacNhan()) Serial.println("# Da xac nhan, thoat muc 3");
            else if (danhGia.ketQua().muc >= 2) { coi.tatTieng(now); Serial.println("# Tat coi 2 phut, canh bao van giu"); }
            break;
          case LENH_TU_KIEM_TRA:
            if (danhGia.ketQua().muc < 2) { dangTuKiemTra = true; tKiemTra = now; Serial.println("# Tu kiem tra: coi, LED, ngat tai 2 s"); }
            break;
          case LENH_LAY_NEN:
            if (danhGia.ketQua().muc < 2) { danhGia.layLaiNen(); daLuuKhi = daLuuKhoi = 0; Serial.println("# Dang lay lai nen, giu khong khi sach 10 s"); }
            else Serial.println("# Dang canh bao, khong lay nen");
            break;
          case LENH_PHAN_CUNG:
            Serial.printf("# --- Kiem tra phan cung nut %u ---\nLoRa:     thanh ghi 0x42 = 0x%02X (dung la 0x12)\n", MA_NUT, chipLoRa & 0xFF);
            camBien.inKiemTra(Serial, m);
            break;
          case LENH_GIA:
            danhGia.datGia(l.x1, l.x2, l.x3, l.giay);
            Serial.printf("# TIN HIEU GIA trong %u s: x1=%.2f x2=%.1f x3=%.2f\n", l.giay, l.x1, l.x2, l.x3);
            break;
        }
      }
      if (dangTuKiemTra && now - tKiemTra >= 2000) dangTuKiemTra = false;
      digitalWrite(CHAN_COI, coi.keu(now) || dangTuKiemTra);
      digitalWrite(CHAN_TAI, danhGia.ketQua().muc < 3 && !dangTuKiemTra);
      nguon.capNhat(camBien.vNguon(), now);
      esp_task_wdt_reset();
      vTaskDelay(pdMS_TO_TICKS(50));
    }
    moc = hetChuKy;
    if ((int32_t)(xTaskGetTickCount() - moc) > 1000) moc = xTaskGetTickCount();   // không đuổi theo chu kỳ đã lỡ
  }
}

// ------------------------------------------------------------ Tác vụ 2: LoRa
SongLoRa song;
GuiTin<SongLoRa> guiTin(song);

// Có cảnh báo cao hơn mức đang gửi thì bỏ tin cũ để gửi tin mới
bool coTinGapHon(uint8_t mucDangGui) {
  esp_task_wdt_reset();
  return mucHienTai > mucDangGui && uxQueueMessagesWaiting(hangGui) > 0;
}

KetQuaGui guiTrangThai(uint8_t loai, uint8_t soLan) {
  GoiTin g;
  if (xQueuePeek(hopTrangThai, &g, pdMS_TO_TICKS(3000)) != pdTRUE) return GUI_THAT_BAI;
  g.loai = loai;
  return guiTin.gui(g, soLan, [&] { return coTinGapHon(g.muc); });
}

// Đo chất lượng LoRa (mục 3.6.2): gửi n tin cách nhau 2 s
void doDuongTruyen(const YeuCauDo &yc) {
  Serial.printf("# Do LoRa: %u tin, %s\n", yc.soTin, yc.phatLai ? "phat lai toi da 5 lan" : "khong phat lai");
  uint16_t dat = 0, i = 0;
  long tong = 0;
  const uint32_t phatTruoc = guiTin.soLanPhat;
  for (; i < yc.soTin; i++) {
    const uint32_t t = millis();
    if (mucHienTai >= 2 || !loraBat || !song.ok()) { Serial.println("# Dung do: dang canh bao hoac LoRa tat"); break; }
    if (guiTrangThai(GOI_DO, yc.phatLai ? SO_LAN_PHAT : 1) == GUI_DUOC) { dat++; tong += guiTin.rssiAck; }
    if ((i + 1) % 50 == 0) Serial.printf("# ... %u/%u tin, co ACK %u\n", i + 1, yc.soTin, dat);
    while (millis() - t < 2000 && mucHienTai < 2) { esp_task_wdt_reset(); vTaskDelay(pdMS_TO_TICKS(20)); }
  }
  if (i) Serial.printf("L,%u,%d,%u,%.2f,%lu,%.1f\n", i, yc.phatLai, dat, 100.0f * dat / i,
                       (unsigned long)(guiTin.soLanPhat - phatTruoc), dat ? (float)tong / dat : 0.0f);
  Serial.println("# Cot: L,so_tin,phat_lai,co_ACK,phan_tram,so_lan_phat,RSSI_ACK. PDR mot chieu xem o Gateway, lenh: do");
}

void tacVuLoRa(void *) {
  esp_task_wdt_add(NULL);
  guiTin.datSoThuTu((uint16_t)(esp_random() ^ ESP.getEfuseMac()));   // Gateway không nhầm với lần chạy trước
  uint32_t tThuLai = 0, tCuoi = 0, nhip = 0;
  bool daKhoiDong = false;                // đã có ACK cho gói "khởi động"
  bool choMoc = false, mocTang1 = false;
  uint32_t t0 = 0, t1 = 0;
  uint8_t mocMuc = 0;
  bool canGui = false, doiMuc = false;    // yêu cầu gửi ngay chưa thực hiện

  song.khoiDong();
  chipLoRa = song.phienBanChip();
  Serial.printf("# LoRa: %s (ma %d), thanh ghi phien ban 0x%02X\n", song.ok() ? "san sang" : "LOI", song.maLoi(), chipLoRa & 0xFF);

  for (;;) {
    esp_task_wdt_reset();
    YeuCauGui y;
    TickType_t cho = pdMS_TO_TICKS(100);
    while (xQueueReceive(hangGui, &y, cho) == pdTRUE) {      // gộp các yêu cầu đang chờ
      cho = 0;
      canGui = true;
      doiMuc |= y.tangMuc;
      if (y.coMoc && !choMoc) { choMoc = true; t0 = y.t0; t1 = y.t1; mocMuc = y.muc; mocTang1 = y.doTang1; }
    }
    const uint32_t now = millis();
    if (!song.ok()) {                                        // module lỗi: khởi động lại mỗi 10 s
      loiLienKet = true;
      if (now - tThuLai < 10000) continue;
      tThuLai = now;
      song.khoiDong();
      chipLoRa = song.phienBanChip();
      if (!song.ok()) continue;
      Serial.println("# LoRa da hoat dong lai");
      canGui = true;
    }
    if (!loraBat) { loiLienKet = true; continue; }

    YeuCauDo yc;
    if (!canGui && mucHienTai < 2 && xQueueReceive(hangDo, &yc, 0) == pdTRUE) {
      doDuongTruyen(yc);
      tCuoi = millis();
      nhip = NHIP_TIM_MS;
      continue;
    }
    // Đang báo động mà chưa có ACK thì thử lại sau 10 s, còn lại theo nhịp tim 30-32 s
    const uint32_t han = (loiLienKet && mucHienTai >= 2) ? GUI_LAI_BAO_DONG_MS : nhip;
    if (!canGui && now - tCuoi < han) continue;

    const uint8_t loai = (doiMuc || mucHienTai >= 2) ? GOI_CANH_BAO : daKhoiDong ? GOI_NHIP_TIM : GOI_KHOI_DONG;
    canGui = doiMuc = false;
    const KetQuaGui kq = guiTrangThai(loai, SO_LAN_PHAT);
    tCuoi = millis();
    nhip = NHIP_TIM_MS + esp_random() % 2000;
    if (kq == GUI_BI_NGAT) continue;                         // vòng sau gửi ngay tin mới
    if (loiLienKet != (kq != GUI_DUOC)) Serial.printf("# Lien ket Gateway: %s\n", kq == GUI_DUOC ? "TOT" : "MAT");
    loiLienKet = kq != GUI_DUOC;
    if (kq == GUI_DUOC) {
      daKhoiDong = true;
      if (choMoc && loai == GOI_CANH_BAO) {                  // T_phòng = t1 - t0, T_trung tâm <= t2 - t0
        Serial.printf("M,%u,%u,%s,%lu,%lu\n", guiTin.soThuTu(), mocMuc, mocTang1 ? "nguong" : "mo",
                      (unsigned long)(t1 - t0), (unsigned long)(tCuoi - t0));
        choMoc = false;
      }
    }
    if (mucHienTai < 2) choMoc = false;
  }
}

// ------------------------------------------------------------ Tác vụ 3: giao diện (loop)
void docNut() {
  static bool truoc = false, daGiu = false;
  static uint32_t tNhan = 0, tDoi = 0;
  const bool nhan = digitalRead(CHAN_NUT) == LOW;
  const uint32_t now = millis();
  if (nhan != truoc && now - tDoi >= 30) {                   // chống dội 30 ms
    truoc = nhan;
    tDoi = now;
    if (nhan) { tNhan = now; daGiu = false; }
    else if (!daGiu) { Lenh l{LENH_NHAN_NUT, 0, 0, 0, 0}; xQueueSend(hangLenh, &l, 0); }
  }
  if (truoc && !daGiu && now - tNhan >= 3000) { daGiu = true; Lenh l{LENH_TU_KIEM_TRA, 0, 0, 0, 0}; xQueueSend(hangLenh, &l, 0); }
}

void capNhatLed() {
  const uint32_t now = millis();
  bool ledDoBat = ledDo(mucHienTai, now), xanh;
  if (choXacNhan) { ledDoBat = (now / 500) % 2; xanh = !ledDoBat; }      // đỏ xanh luân phiên: hết nguy hiểm, chờ xác nhận
  else if (loiLienKet) xanh = (now / 500) % 2;               // xanh nháy chậm: mất liên kết Gateway
  else if (coLoiCamBien) xanh = (now / 100) % 2;             // xanh nháy nhanh: lỗi cảm biến
  else xanh = mucHienTai == 0;
  if (dangTuKiemTra) ledDoBat = xanh = true;
  digitalWrite(CHAN_LED_DO, ledDoBat);
  digitalWrite(CHAN_LED_XANH, xanh);
}

void inTroGiup() {
  Serial.println(
      "# Lenh:\n"
      "#   test              kiem tra phan cung (Bang 3.1)\n"
      "#   log 0|1           tat/bat dong du lieu moi giay\n"
      "#   mo x1 x2 x3       tinh z; go 'mo' khong kem so de doi chieu Bang 2.13\n"
      "#   gia x1 x2 x3 s    tao tin hieu gia trong s giay de thu chuc nang\n"
      "#                     vi du: gia 0 40 0.4 60 (muc 2), gia 6 80 0.8 60 (muc 3)\n"
      "#   nut               giong nhan nut: tat coi hoac xac nhan het nguy hiem\n"
      "#   nen               lay lai gia tri nen trong khong khi sach\n"
      "#   lora 0|1          tat/bat LoRa bang phan mem (Bang 3.8)\n"
      "#   do n 0|1          gui n tin de do LoRa; 0 = khong phat lai, 1 = co phat lai\n"
      "# Cot dong D: ms,T,x1,vKhi,nenKhi,x2,vKhoi,nenKhoi,x3,z,tang1,muc,co\n"
      "# Cot dong M: so_thu_tu,muc,tang,T_phong_ms,T_trung_tam_ms");
}

void xuLyLenh(char *s) {
  float a = 0, b = 0, c = 0;
  int n = 0, k = 0;
  if (!strcmp(s, "test")) {
    Lenh l{LENH_PHAN_CUNG, 0, 0, 0, 0};
    xQueueSend(hangLenh, &l, 0);
    l.loai = LENH_TU_KIEM_TRA;
    xQueueSend(hangLenh, &l, 0);
  }
  else if (sscanf(s, "log %d", &n) == 1) inLog = n;
  else if (!strcmp(s, "mo")) {
    const float B[7][4] = {{0, 0, 0, 10}, {.2f, 80, .05f, 35}, {0, 0, .8f, 35}, {1, 45, .15f, 53.8f}, {.3f, 30, .3f, 62.3f}, {1, 30, .4f, 69.3f}, {5, 60, .7f, 90}};
    for (auto &r : B) Serial.printf("# mo(%.1f; %.0f; %.2f) = %.1f, Bang 2.13: %.1f\n", r[0], r[1], r[2], suyLuanMo(r[0], r[1], r[2]), r[3]);
  } else if (sscanf(s, "mo %f %f %f", &a, &b, &c) == 3) {
    const uint32_t t = micros();
    const float z = suyLuanMo(a, b, c);
    Serial.printf("# z = %.1f, muc %u, tinh trong %lu us\n", z, mucTheoZ(z), (unsigned long)(micros() - t));
  } else if (sscanf(s, "gia %f %f %f %d", &a, &b, &c, &n) == 4 && n > 0 && n <= 600) {
    Lenh l{LENH_GIA, a, b, c, (uint16_t)n};
    xQueueSend(hangLenh, &l, 0);
  } else if (!strcmp(s, "nut")) { Lenh l{LENH_NHAN_NUT, 0, 0, 0, 0}; xQueueSend(hangLenh, &l, 0); }
  else if (!strcmp(s, "nen")) { Lenh l{LENH_LAY_NEN, 0, 0, 0, 0}; xQueueSend(hangLenh, &l, 0); }
  else if (sscanf(s, "lora %d", &n) == 1) { loraBat = n; Serial.printf("# LoRa %s\n", n ? "bat" : "tat"); }
  else if (sscanf(s, "do %d %d", &n, &k) == 2 && n > 0 && n <= 5000) { YeuCauDo y{(uint16_t)n, k != 0}; xQueueSend(hangDo, &y, 0); }
  else inTroGiup();
}

void docSerial() {
  static char s[64];
  static size_t n = 0;
  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (n) { s[n] = 0; xuLyLenh(s); }
      n = 0;
    } else if (n < sizeof s - 1) s[n++] = ch;
  }
}

void setup() {
  // Đưa còi về mức tắt trước mọi việc khác
  pinMode(CHAN_COI, OUTPUT);
  digitalWrite(CHAN_COI, LOW);
  pinMode(CHAN_TAI, OUTPUT);
  digitalWrite(CHAN_TAI, HIGH);
  pinMode(CHAN_LED_DO, OUTPUT);
  pinMode(CHAN_LED_XANH, OUTPUT);
  pinMode(CHAN_NUT, INPUT_PULLUP);

  Serial.begin(115200);
  delay(200);
  Serial.printf("\n# NUT PHONG %u - khoi dong, ly do reset %d\n", MA_NUT, (int)esp_reset_reason());
  static_assert(MA_NUT >= 1 && MA_NUT <= 2, "MA_NUT phai la 1 hoac 2");
  inTroGiup();

  hangLenh = xQueueCreate(8, sizeof(Lenh));
  hangGui = xQueueCreate(8, sizeof(YeuCauGui));
  hopTrangThai = xQueueCreate(1, sizeof(GoiTin));
  hangDo = xQueueCreate(1, sizeof(YeuCauDo));

  // Watchdog 10 s: chương trình treo thì ESP32 tự khởi động lại
  esp_task_wdt_config_t w = {.timeout_ms = 10000, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);

  camBien.khoiDong();
  xTaskCreatePinnedToCore(tacVuDo, "do", 6144, NULL, 5, NULL, 1);
  xTaskCreatePinnedToCore(tacVuLoRa, "lora", 6144, NULL, 3, NULL, 1);
}

void loop() {
  docNut();
  capNhatLed();
  docSerial();
  delay(10);
}
