/*
  Gateway.ino - Bộ trung tâm của hệ thống cảnh báo cháy sớm đa cảm biến LoRa
  Bo mạch : ESP32 DevKit 30 chân (chọn "ESP32 Dev Module")
  Thư viện: RadioLib, U8g2 (Wi-Fi, web, HTTPS có sẵn trong lõi ESP32)

  Lần đầu dùng: mở Serial Monitor 115200, gõ lệnh wifi, token, chat (gõ help để xem).

  Các tác vụ (Bảng 2.14):
    tacVuLoRa     lõi 1, ưu tiên 4: nhận tin, trả ACK, phát hiện mất kết nối, còi trung tâm
    loop()        lõi 1, ưu tiên 1: nút nhấn, LED, OLED, lệnh từ Serial Monitor
    tacVuWeb      lõi 0, ưu tiên 2: Wi-Fi, trang giám sát, ghi nhật ký
    tacVuTelegram lõi 0, ưu tiên 1: gửi tin từ hàng đợi
  Mạng bị treo không làm chậm LoRa và còi.
*/
#include <HTTPClient.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <esp_task_wdt.h>
#include <time.h>
#include "BaoDong.h"
#include "CauHinh.h"
#include "GiaoThuc.h"
#include "HangTin.h"
#include "ManHinh.h"
#include "QuanLy.h"
#include "SongLoRa.h"
#include "TrangWeb.h"

// ------------------------------------------------------------ Dữ liệu dùng chung, khóa bằng mutex
SemaphoreHandle_t khoa;
QuanLy quanLy;
BoCoi coi;
HangTin hangTin;
struct Khoa {                             // tự mở khóa khi ra khỏi khối lệnh
  Khoa() { xSemaphoreTake(khoa, portMAX_DELAY); }
  ~Khoa() { xSemaphoreGive(khoa); }
};

struct DongNhatKy { uint32_t ms; GoiTin g; int8_t rssi; float snr; bool trung; };
QueueHandle_t hangNhatKy;                 // LoRa -> web: ghi vào flash

struct CauHinhMang { String ssid, matKhau, token, chatId, matKhauAp, tenAp; } mang;   // chỉ đổi khi giữ khóa

volatile bool matDien = false, coWifi = false, loraOk = false, dangTuKiemTra = false;
volatile bool noiLaiWifi = false, dongBoGio = false, thuTelegram = false, xoaNhatKy = false;
volatile int chipLoRa = -1;
volatile uint32_t tTuKiemTra = 0;

// ------------------------------------------------------------ Thời gian
bool coGio() { return time(nullptr) > 1700000000; }

// Giờ thực của một thời điểm tính bằng millis()
String gioCua(uint32_t ms, const char *dang = "%H:%M:%S %d/%m/%Y") {
  if (!coGio()) {
    const uint32_t s = ms / 1000;
    char b[40];
    snprintf(b, sizeof b, "%02lu:%02lu:%02lu sau khi Gateway bật", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
    return b;
  }
  const time_t t = time(nullptr) - (time_t)((millis() - ms) / 1000);
  struct tm k;
  localtime_r(&t, &k);
  char b[40];
  strftime(b, sizeof b, dang, &k);
  return b;
}

// ------------------------------------------------------------ Tác vụ LoRa và còi trung tâm
SongLoRa song;

// Gọi khi đang giữ khóa
void xuLySuKien(const SuKien *sk, int n, uint32_t now) {
  for (int i = 0; i < n; i++) {
    hangTin.them(sk[i]);
    if (sk[i].loai == SK_BAO_DONG) coi.huyTat();             // có báo động mới: còi kêu lại ngay
    if (sk[i].loai == SK_MAT_KET_NOI) coi.bipNgan(now);
  }
  coi.datMuc(quanLy.mucCaoNhat());
}

void tacVuLoRa(void *) {
  esp_task_wdt_add(NULL);
  uint32_t tThuLai = millis(), tKiemTra = 0, tNhanCuoi = millis();
  loraOk = song.khoiDong();
  chipLoRa = song.phienBanChip();
  Serial.printf("# LoRa: %s (ma %d), thanh ghi phien ban 0x%02X\n", loraOk ? "san sang" : "LOI", song.maLoi(), chipLoRa & 0xFF);
  if (loraOk) song.batThu();

  for (;;) {
    esp_task_wdt_reset();
    uint8_t b[DAI_GOI];
    GoiTin g;
    const size_t n = song.ok() ? song.thu(b, sizeof b, 20) : 0;
    if (n && giaiMa(b, n, g) && g.dich == MA_GATEWAY && g.nguon >= 1 && g.nguon <= SO_PHONG) {
      const uint32_t now = millis();
      const int rssi = song.rssi;
      const float snr = song.snr;
      tNhanCuoi = now;
      // 1. Trả ACK trước, để nút phòng không phát lại vô ích
      GoiAck a;
      a.nguon = MA_GATEWAY;
      a.dich = g.nguon;
      a.soThuTu = g.soThuTu;
      {
        Khoa k;
        if (coi.keu(now)) a.trangThai |= GW_COI_KEU;
        if (coi.dangTat(now)) a.trangThai |= GW_TAT_COI;
      }
      if (matDien) a.trangThai |= GW_MAT_DIEN;
      if (coWifi) a.trangThai |= GW_CO_WIFI;
      uint8_t ba[DAI_ACK];
      dongGoiAck(a, ba);
      vTaskDelay(pdMS_TO_TICKS(5));                          // chờ nút phòng chuyển sang thu
      song.phat(ba, DAI_ACK);
      song.batThu();
      // 2. Cập nhật trạng thái, còi, hàng đợi Telegram
      bool trung;
      SuKien sk[4];
      {
        Khoa k;
        xuLySuKien(sk, quanLy.xuLy(g, rssi, snr, now, sk, trung), now);
      }
      const DongNhatKy d{now, g, (int8_t)constrain(rssi, -127, 0), snr, trung};
      xQueueSend(hangNhatKy, &d, 0);
    }

    const uint32_t now = millis();
    if (now - tKiemTra >= 500) {
      tKiemTra = now;
      SuKien sk[SO_PHONG];
      Khoa k;
      xuLySuKien(sk, quanLy.kiemTra(now, sk), now);
    }
    // Module lỗi, hoặc quá lâu không nhận gói nào: khởi động lại module
    if ((!song.ok() && now - tThuLai >= 10000) || now - tNhanCuoi >= MAT_KET_NOI_MS) {
      tThuLai = tNhanCuoi = now;
      if (song.khoiDong()) song.batThu();
      chipLoRa = song.phienBanChip();
    }
    loraOk = song.ok();
    if (!song.ok()) vTaskDelay(pdMS_TO_TICKS(20));

    bool keu;
    {
      Khoa k;
      keu = coi.keu(now);
    }
    if (dangTuKiemTra && now - tTuKiemTra >= 2000) dangTuKiemTra = false;
    digitalWrite(CHAN_COI, keu || dangTuKiemTra);
  }
}

// ------------------------------------------------------------ Nhật ký CSV trong flash
constexpr const char *TEP_MOI = "/log.csv", *TEP_CU = "/log_cu.csv";
constexpr const char *DAU_CSV =
    "thoi_gian,giay_tu_khi_bat,phong,loai,so_thu_tu,muc,nhiet_do_C,tang_nhiet_C_phut,khi_phan_tram,khoi_mV,rui_ro,co,rssi_dBm,snr_dB,rssi_ack_dBm,goi_trung\n";
bool coFlash = false;

void ghiNhatKy() {
  static uint32_t tGhi = 0;
  if (xoaNhatKy) {
    xoaNhatKy = false;
    LittleFS.remove(TEP_MOI);
    LittleFS.remove(TEP_CU);
    Serial.println("# Da xoa nhat ky");
  }
  if (uxQueueMessagesWaiting(hangNhatKy) == 0 || (millis() - tGhi < 3000 && uxQueueMessagesWaiting(hangNhatKy) < 10)) return;
  tGhi = millis();
  DongNhatKy d;
  if (!coFlash) { while (xQueueReceive(hangNhatKy, &d, 0) == pdTRUE) {} return; }
  File f = LittleFS.open(TEP_MOI, "a");
  if (!f) return;
  while (xQueueReceive(hangNhatKy, &d, 0) == pdTRUE) {
    char s[160];
    const String gio = coGio() ? gioCua(d.ms, "%Y-%m-%d %H:%M:%S") : String();
    snprintf(s, sizeof s, "%s,%lu.%03lu,%u,%u,%u,%u,%.2f,%.1f,%u,%u,%u,0x%02X,%d,%.1f,%d,%d\n", gio.c_str(), (unsigned long)(d.ms / 1000),
             (unsigned long)(d.ms % 1000), d.g.nguon, d.g.loai, d.g.soThuTu, d.g.muc, d.g.nhietDo, d.g.tocDo, d.g.khi, d.g.khoi,
             d.g.ruiRo, d.g.co, d.rssi, d.snr, d.g.rssiAck, d.trung);
    f.print(s);
  }
  const size_t dai = f.size();
  f.close();
  if (dai > DAI_NHAT_KY) {
    LittleFS.remove(TEP_CU);
    LittleFS.rename(TEP_MOI, TEP_CU);
  }
}

// ------------------------------------------------------------ Tác vụ web và Wi-Fi
WebServer server(80);

String taoJson() {
  QuanLy q;
  bool dangTat, baoDong;
  int cho;
  {
    Khoa k;
    q = quanLy;
    dangTat = coi.dangTat(millis());
    baoDong = quanLy.mucCaoNhat() >= 2;
    cho = hangTin.soTin();
  }
  const uint32_t now = millis();
  String j;
  j.reserve(900);
  char s[420];
  snprintf(s, sizeof s, "{\"gio\":\"%s\",\"mat_dien\":%s,\"wifi\":%s,\"lora\":%s,\"dang_tat\":%s,\"co_the_tat\":%s,\"telegram_cho\":%d,\"phong\":[",
           coGio() ? gioCua(now).c_str() : "", matDien ? "true" : "false", coWifi ? "true" : "false", loraOk ? "true" : "false",
           dangTat ? "true" : "false", baoDong && !dangTat ? "true" : "false", cho);
  j += s;
  for (int i = 0; i < SO_PHONG; i++) {
    const Phong &p = q.phong[i];
    const GoiTin &g = p.tin;
    char nhiet[12] = "null";
    if (!isnan(g.nhietDo)) snprintf(nhiet, sizeof nhiet, "%.2f", g.nhietDo);
    auto co = [&](uint8_t c) { return (g.co & c) ? "true" : "false"; };
    snprintf(s, sizeof s,
             "%s{\"id\":%d,\"co_tin\":%s,\"mat_ket_noi\":%s,\"muc\":%u,\"nhiet\":%s,\"toc_do\":%.1f,\"khi\":%u,\"khoi\":%u,\"rui_ro\":%u,"
             "\"mat_dien\":%s,\"dang_say\":%s,\"loi_nhiet\":%s,\"loi_khi\":%s,\"loi_khoi\":%s,\"lech_nen\":%s,\"rssi\":%d,\"snr\":%.1f,\"tuoi\":%lu}",
             i ? "," : "", i + 1, p.coTin ? "true" : "false", p.matKetNoi ? "true" : "false", g.muc, nhiet, g.tocDo, g.khi, g.khoi, g.ruiRo,
             co(CO_MAT_DIEN), co(CO_DANG_SAY), co(CO_LOI_NHIET), co(CO_LOI_KHI), co(CO_LOI_KHOI), co(CO_LECH_NEN), p.rssi, p.snr,
             (unsigned long)((now - p.tNhan) / 1000));
    j += s;
  }
  j += "]}";
  return j;
}

void guiTrangThai() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", taoJson());
}

void guiNhatKy() {
  server.sendHeader("Content-Disposition", "attachment; filename=nhat_ky_gateway.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv; charset=utf-8", "");
  server.sendContent(DAU_CSV);
  static char b[1024];
  for (const char *ten : {TEP_CU, TEP_MOI}) {
    if (!coFlash || !LittleFS.exists(ten)) continue;
    File f = LittleFS.open(ten, "r");
    size_t n;
    while (f && (n = f.readBytes(b, sizeof b)) > 0) {
      if (!server.client().connected()) return;
      server.sendContent(b, n);
      vTaskDelay(1);
    }
  }
  server.sendContent("");
}

void tatCoiTuWeb() {
  // Yêu cầu tiêu đề riêng để trang web lạ không thể ra lệnh thay người dùng
  if (server.header("X-Bao-Chay") != "1") { server.send(403, "text/plain", "Thieu tieu de X-Bao-Chay: 1"); return; }
  { Khoa k; coi.tatTieng(millis()); }
  Serial.println("# Tat coi trung tam 2 phut (tu web)");
  server.send(200, "application/json", "{\"ok\":true}");
}

void quanLyWifi() {
  static uint32_t tThu = 0;
  static bool truoc = false, daThu = false;
  coWifi = WiFi.status() == WL_CONNECTED;
  if (coWifi != truoc) {
    truoc = coWifi;
    Serial.printf("# Wi-Fi nha tro: %s %s\n", coWifi ? "da noi, IP" : "mat ket noi", coWifi ? WiFi.localIP().toString().c_str() : "");
    if (coWifi && !dongBoGio) { configTzTime(MUI_GIO, MAY_CHU_GIO_1, MAY_CHU_GIO_2); dongBoGio = true; }
  }
  if (coWifi && !noiLaiWifi) return;
  // Mỗi lần dò Wi-Fi làm mạng của Gateway gián đoạn, nên dò thưa khi có người đang xem web qua SoftAP
  const uint32_t cho = WiFi.softAPgetStationNum() > 0 ? 300000 : 30000;
  if (!noiLaiWifi && daThu && millis() - tThu < cho) return;
  String ssid, mk;
  { Khoa k; ssid = mang.ssid; mk = mang.matKhau; }
  noiLaiWifi = false;
  daThu = true;
  tThu = millis();
  if (ssid.length()) { WiFi.disconnect(); WiFi.begin(ssid.c_str(), mk.c_str()); }
}

void tacVuWeb(void *) {
  coFlash = LittleFS.begin(true);
  Serial.printf("# Nhat ky trong flash: %s\n", coFlash ? "san sang" : "LOI");
  WiFi.persistent(false);                 // cấu hình đã lưu riêng trong NVS
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);           // tự quản lý việc nối lại ở quanLyWifi()
  {
    Khoa k;
    WiFi.softAP(mang.tenAp.c_str(), mang.matKhauAp.c_str());
  }
  const char *tieuDe[] = {"X-Bao-Chay"};
  server.collectHeaders(tieuDe, 1);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", TRANG_WEB); });
  server.on("/api/status", HTTP_GET, guiTrangThai);
  server.on("/api/log", HTTP_GET, guiNhatKy);
  server.on("/api/silence", HTTP_POST, tatCoiTuWeb);
  server.onNotFound([] { server.send(404, "text/plain", "Khong co trang nay"); });
  server.begin();
  for (;;) {
    quanLyWifi();
    server.handleClient();
    ghiNhatKy();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ------------------------------------------------------------ Tác vụ Telegram
extern const uint8_t boChungChi[] asm("_binary_x509_crt_bundle_start");     // chứng chỉ gốc có sẵn trong lõi ESP32
extern const uint8_t hetChungChi[] asm("_binary_x509_crt_bundle_end");

String noiDungTin(const SuKien &s) {
  const String ten = s.phong ? "Phòng " + String(s.phong) : String("Gateway");
  String t;
  switch (s.loai) {
    case SK_BAO_DONG: t = (s.tin.muc == 3 ? "🔥 NGUY HIỂM - " : "⚠️ CẢNH BÁO - ") + ten + "\\nMức " + s.tin.muc + ", rủi ro " + s.tin.ruiRo + "/100"; break;
    case SK_HET_BAO_DONG: t = "✅ " + ten + " đã hết báo động"; break;
    case SK_MAT_KET_NOI: t = "📡 Mất kết nối với " + ten + ". Cần tới kiểm tra."; break;
    case SK_CO_KET_NOI: t = "📡 " + ten + " đã kết nối lại"; break;
    case SK_MAT_DIEN: t = "🔋 " + ten + " mất điện lưới, đang chạy bằng pin"; break;
    case SK_CO_DIEN: t = "🔌 " + ten + " đã có điện lưới"; break;
  }
  if (s.loai == SK_BAO_DONG) {
    t += isnan(s.tin.nhietDo) ? String("\\nNhiệt độ: lỗi cảm biến") : "\\nNhiệt độ " + String(s.tin.nhietDo, 1) + " °C, tăng " + String(s.tin.tocDo, 1) + " °C/phút";
    t += "\\nKhí tăng " + String(s.tin.khi) + " %, khói tăng " + String(s.tin.khoi / 1000.0, 2) + " V";
  }
  t += "\\nThời điểm: " + gioCua(s.ms);
  if (s.loai == SK_BAO_DONG && s.tin.muc == 3) t += "\\nKiểm tra ngay. Nếu có cháy, gọi 114.";
  return t;
}

// Trả về mã HTTP; 200 là thành công
int guiTelegram(const String &noiDung) {
  String token, chat;
  { Khoa k; token = mang.token; chat = mang.chatId; }
  if (!token.length() || !chat.length()) return 0;
  WiFiClientSecure c;
  c.setCACertBundle(boChungChi, hetChungChi - boChungChi);   // kiểm tra chứng chỉ máy chủ
  c.setHandshakeTimeout(10);
  HTTPClient h;
  h.setConnectTimeout(8000);
  h.setTimeout(8000);
  if (!h.begin(c, "https://api.telegram.org/bot" + token + "/sendMessage")) return -1;
  h.addHeader("Content-Type", "application/json");
  const int ma = h.POST("{\"chat_id\":\"" + chat + "\",\"text\":\"" + noiDung + "\"}");
  h.end();
  return ma;
}

void tacVuTelegram(void *) {
  uint32_t cho = 0, tThu = 0;
  bool daBao = false;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(200));
    if (thuTelegram) {
      thuTelegram = false;
      const int ma = coWifi ? guiTelegram("Tin thử từ Gateway cảnh báo cháy") : -1;
      Serial.printf("# Telegram: %s (ma %d)\n", ma == 200 ? "gui duoc" : ma == 0 ? "chua co token hoac chat id" : "THAT BAI", ma);
    }
    if (!coWifi) { cho = 0; continue; }                      // có mạng lại thì gửi ngay
    if (cho && millis() - tThu < cho) continue;
    SuKien s;
    uint32_t id;
    { Khoa k; if (!hangTin.xem(s, id)) continue; }
    const int ma = guiTelegram(noiDungTin(s));
    tThu = millis();
    if (ma == 0) {                                           // chưa cấu hình Telegram: bỏ tin
      if (!daBao) { Serial.println("# Chua cau hinh Telegram (lenh token va chat), bo qua cac tin"); daBao = true; }
      Khoa k;
      hangTin.xong(id);
    } else if (ma == 200) {
      cho = 0;
      Serial.printf("# Telegram: da gui, tre %lu ms ke tu su kien\n", (unsigned long)(millis() - s.ms));
      Khoa k;
      hangTin.xong(id);
    } else {
      cho = choGuiLai(cho);
      Serial.printf("# Telegram: loi %d, thu lai sau %lu s\n", ma, (unsigned long)(cho / 1000));
    }
  }
}

// ------------------------------------------------------------ Tác vụ giao diện (loop)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, CHAN_SCL, CHAN_SDA);
bool coOled = false;
int trang = 0;
DoNguonLuoi nguon;

bool timOled() {
  Wire.beginTransmission(0x3C);
  return Wire.endTransmission() == 0;
}

struct Nut {
  int chan;
  bool truoc = false, daGiu = false;
  uint32_t tNhan = 0, tDoi = 0;
  explicit Nut(int c) : chan(c) {}
  int doc() {                             // 1: nhấn ngắn, 2: giữ 3 s, 0: không có gì
    const bool nhan = digitalRead(chan) == LOW;
    const uint32_t now = millis();
    if (nhan != truoc && now - tDoi >= 30) {
      truoc = nhan;
      tDoi = now;
      if (nhan) { tNhan = now; daGiu = false; }
      else if (!daGiu) return 1;
    }
    if (truoc && !daGiu && now - tNhan >= 3000) { daGiu = true; return 2; }
    return 0;
  }
};
Nut nutTat(CHAN_NUT_TAT), nutMenu(CHAN_NUT_MENU);

void tuKiemTra() {
  tTuKiemTra = millis();
  dangTuKiemTra = true;
  Serial.println("# Tu kiem tra: coi va LED 2 s");
}

void capNhatManHinh() {
  static uint32_t tVe = 0, tTim = 0;
  const uint32_t now = millis();
  if (!coOled) {
    if (now - tTim < 10000) return;       // rút ra cắm lại thì tự nhận
    tTim = now;
    if (!(coOled = timOled())) return;
    oled.begin();
  }
  if (now - tVe < 500) return;
  tVe = now;
  if (!timOled()) { coOled = false; return; }
  static QuanLy q;
  static ThongTinChung t;
  {
    Khoa k;
    q = quanLy;
    strlcpy(t.tenAp, mang.tenAp.c_str(), sizeof t.tenAp);
    strlcpy(t.matKhauAp, mang.matKhauAp.c_str(), sizeof t.matKhauAp);
  }
  t.matDien = matDien;
  t.coWifi = coWifi;
  t.loraOk = loraOk;
  strlcpy(t.gio, coGio() ? gioCua(now, "%H:%M").c_str() : "", sizeof t.gio);
  strlcpy(t.ipSta, WiFi.localIP().toString().c_str(), sizeof t.ipSta);
  veManHinh(oled.getU8g2(), trang, q, t, now);
  oled.sendBuffer();
}

void capNhatLed() {
  const uint32_t now = millis();
  uint8_t muc;
  bool matKn;
  { Khoa k; muc = quanLy.mucCaoNhat(); matKn = quanLy.coMatKetNoi(); }
  bool batDo = ledDo(muc, now);
  bool batXanh = (matKn || !loraOk || matDien) ? (now / 500) % 2 : muc == 0;   // xanh nháy: có sự cố cần kiểm tra
  if (dangTuKiemTra) batDo = batXanh = true;
  digitalWrite(CHAN_LED_DO, batDo);
  digitalWrite(CHAN_LED_XANH, batXanh);
}

void docNguon() {
  static uint32_t t = 0;
  const uint32_t now = millis();
  if (now - t < 50) return;
  t = now;
  const bool truoc = matDien;
  matDien = nguon.capNhat(analogReadMilliVolts(CHAN_NGUON) / 1000.0f, now);
  if (matDien != truoc) {
    Serial.printf("# Gateway: %s\n", matDien ? "mat dien luoi, chay bang pin" : "co dien luoi");
    SuKien s{matDien ? SK_MAT_DIEN : SK_CO_DIEN, 0, now, GoiTin()};
    Khoa k;
    hangTin.them(s);
  }
}

void luuChuoi(const char *ten, const String &v) {
  Preferences p;
  p.begin("gateway", false);
  p.putString(ten, v);
  p.end();
}

void inTroGiup() {
  Serial.println(
      "# Lenh:\n"
      "#   wifi TEN|MAT_KHAU   mang Wi-Fi cua nha tro\n"
      "#   token MA            ma token cua bot Telegram\n"
      "#   chat SO             chat id nhan tin\n"
      "#   tele                gui thu mot tin Telegram\n"
      "#   ap MAT_KHAU         doi mat khau mang cua Gateway (it nhat 8 ky tu)\n"
      "#   xem                 trang thai cac phong va mang\n"
      "#   test                kiem tra phan cung (Bang 3.1)\n"
      "#   do                  thong ke goi do LoRa (Bang 3.10)\n"
      "#   do xoa              xoa thong ke truoc khi do vi tri moi\n"
      "#   log xoa             xoa nhat ky trong flash");
}

void inTrangThai() {
  QuanLy q;
  String ssid, ten;
  bool coToken, coChat;
  { Khoa k; q = quanLy; ssid = mang.ssid; ten = mang.tenAp; coToken = mang.token.length(); coChat = mang.chatId.length(); }
  Serial.printf("# Mang Gateway: %s, http://192.168.4.1 (mat khau xem tren OLED, trang 4)\n", ten.c_str());
  Serial.printf("# Wi-Fi nha tro: \"%s\", %s %s\n", ssid.c_str(), coWifi ? "da noi" : "chua noi", coWifi ? WiFi.localIP().toString().c_str() : "");
  Serial.printf("# Telegram: token %s, chat id %s\n", coToken ? "da co" : "CHUA CO", coChat ? "da co" : "CHUA CO");
  Serial.printf("# Gio: %s | nguon luoi: %s | bo nho trong: %lu byte\n", coGio() ? gioCua(millis()).c_str() : "chua co", matDien ? "MAT" : "co", (unsigned long)ESP.getFreeHeap());
  for (int i = 0; i < SO_PHONG; i++) {
    const Phong &p = q.phong[i];
    if (!p.coTin) { Serial.printf("# Phong %d: %s\n", i + 1, p.matKetNoi ? "mat ket noi, chua co tin nao" : "dang cho tin"); continue; }
    Serial.printf("# Phong %d: muc %u, T=%.2f, x1=%.1f, khi +%u %%, khoi +%u mV, z=%u, co 0x%02X, RSSI %d, SNR %.1f, %lu s truoc%s\n", i + 1, p.tin.muc,
                  p.tin.nhietDo, p.tin.tocDo, p.tin.khi, p.tin.khoi, p.tin.ruiRo, p.tin.co, p.rssi, p.snr, (unsigned long)((millis() - p.tNhan) / 1000),
                  p.matKetNoi ? ", MAT KET NOI" : "");
  }
}

void inThongKe() {
  QuanLy q;
  { Khoa k; q = quanLy; }
  for (int i = 0; i < SO_PHONG; i++) {
    const Phong &p = q.phong[i];
    if (!p.doNhan) { Serial.printf("# Phong %d: chua co goi do\n", i + 1); continue; }
    const uint16_t khoang = (uint16_t)(p.doCuoi - p.doDau) + 1;   // đúng cả khi số thứ tự quay vòng
    Serial.printf("P,%d,%lu,%u,%.2f,%.1f,%.1f\n", i + 1, (unsigned long)p.doNhan, khoang, 100.0f * p.doNhan / khoang, p.tongRssi / p.doNhan, p.tongSnr / p.doNhan);
  }
  Serial.println("# Cot: P,phong,so_goi_nhan,khoang_so_thu_tu,PDR_%,RSSI_tb,SNR_tb");
  Serial.println("# Neu mat goi o dau hoac cuoi dot do, tinh lai PDR = so_goi_nhan / so tin da gui ben nut phong");
}

void xuLyLenh(String s) {
  s.trim();
  if (s.startsWith("wifi ")) {
    const int v = s.indexOf('|');
    if (v < 0) { Serial.println("# Dung dang: wifi TEN|MAT_KHAU"); return; }
    const String ten = s.substring(5, v), mk = s.substring(v + 1);
    { Khoa k; mang.ssid = ten; mang.matKhau = mk; }
    luuChuoi("ssid", ten);
    luuChuoi("mk", mk);
    noiLaiWifi = true;
    Serial.println("# Da luu, dang noi Wi-Fi");
  } else if (s.startsWith("token ") || s.startsWith("chat ")) {
    const bool laToken = s[0] == 't';
    const String v = s.substring(laToken ? 6 : 5);
    for (char ch : v) if (!isalnum((unsigned char)ch) && !strchr(":_-@", ch)) { Serial.println("# Gia tri co ky tu khong hop le"); return; }
    { Khoa k; (laToken ? mang.token : mang.chatId) = v; }
    luuChuoi(laToken ? "token" : "chat", v);
    Serial.println("# Da luu. Go 'tele' de gui thu.");
  } else if (s.startsWith("ap ")) {
    const String v = s.substring(3);
    if (v.length() < 8 || v.length() > 20) { Serial.println("# Mat khau phai tu 8 den 20 ky tu"); return; }
    { Khoa k; mang.matKhauAp = v; }
    luuChuoi("ap", v);
    Serial.println("# Da luu, co hieu luc sau khi khoi dong lai Gateway");
  } else if (s == "tele") thuTelegram = true;
  else if (s == "xem") inTrangThai();
  else if (s == "do") inThongKe();
  else if (s == "do xoa") { { Khoa k; quanLy.xoaThongKe(); } Serial.println("# Da xoa thong ke"); }
  else if (s == "log xoa") xoaNhatKy = true;
  else if (s == "test") {
    Serial.printf("# --- Kiem tra phan cung Gateway ---\nLoRa:  thanh ghi 0x42 = 0x%02X (dung la 0x12)\n", chipLoRa & 0xFF);
    Serial.printf("OLED:  dia chi 0x3C %s\n", timOled() ? "co tra loi" : "KHONG THAY");
    Serial.printf("Nguon: GPIO39 = %.2f V (co dien khoang 3,0 V; mat dien gan 0 V)\n", analogReadMilliVolts(CHAN_NGUON) / 1000.0f);
    tuKiemTra();
  } else inTroGiup();
}

void docSerial() {
  static String s;
  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (s.length()) xuLyLenh(s);
      s = "";
    } else if (s.length() < 160) s += ch;
  }
}

void setup() {
  // Đưa còi về mức tắt trước mọi việc khác
  pinMode(CHAN_COI, OUTPUT);
  digitalWrite(CHAN_COI, LOW);
  pinMode(CHAN_LED_DO, OUTPUT);
  pinMode(CHAN_LED_XANH, OUTPUT);
  pinMode(CHAN_NUT_TAT, INPUT_PULLUP);
  pinMode(CHAN_NUT_MENU, INPUT_PULLUP);
  analogSetPinAttenuation(CHAN_NGUON, ADC_11db);

  Serial.begin(115200);
  delay(200);
  Serial.printf("\n# GATEWAY - khoi dong, ly do reset %d\n", (int)esp_reset_reason());

  khoa = xSemaphoreCreateMutex();
  hangNhatKy = xQueueCreate(24, sizeof(DongNhatKy));

  Preferences p;
  p.begin("gateway", false);
  mang.ssid = p.getString("ssid", "");
  mang.matKhau = p.getString("mk", "");
  mang.token = p.getString("token", "");
  mang.chatId = p.getString("chat", "");
  mang.matKhauAp = p.getString("ap", "");
  if (mang.matKhauAp.length() < 8) {      // lần đầu: tạo mật khẩu ngẫu nhiên, xem trên OLED trang 4
    char b[12];
    snprintf(b, sizeof b, "%08lu", (unsigned long)(esp_random() % 100000000UL));
    mang.matKhauAp = b;
    p.putString("ap", mang.matKhauAp);
  }
  p.end();
  char ten[24];
  snprintf(ten, sizeof ten, "BaoChay-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  mang.tenAp = ten;
  Serial.printf("# Mang cua Gateway: %s, mat khau %s, trang giam sat http://192.168.4.1\n", ten, mang.matKhauAp.c_str());
  inTroGiup();

  Wire.begin(CHAN_SDA, CHAN_SCL);
  Wire.setTimeOut(50);
  if ((coOled = timOled())) oled.begin();
  else Serial.println("# Khong thay OLED o dia chi 0x3C");

  // Watchdog 10 s: chương trình treo thì ESP32 tự khởi động lại
  esp_task_wdt_config_t w = {.timeout_ms = 10000, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);

  xTaskCreatePinnedToCore(tacVuLoRa, "lora", 6144, NULL, 4, NULL, 1);
  xTaskCreatePinnedToCore(tacVuWeb, "web", 8192, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(tacVuTelegram, "telegram", 10240, NULL, 1, NULL, 0);
}

void loop() {
  if (nutTat.doc() == 1) {
    Khoa k;
    coi.tatTieng(millis());
    Serial.println("# Nut tat coi: tat tieng 2 phut neu dang bao dong");
  }
  const int m = nutMenu.doc();
  if (m == 1) trang = (trang + 1) % SO_TRANG;
  if (m == 2) tuKiemTra();
  docNguon();
  capNhatLed();
  capNhatManHinh();
  docSerial();
  delay(10);
}
