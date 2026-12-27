// sx1278.chip.c - Mô phỏng module LoRa SX1278 Ra-02 cho Wokwi
// Mô phỏng các thanh ghi và thời gian phát mà chương trình dùng. Không mô phỏng suy hao sóng.
// Wokwi trên web chỉ chạy một ESP32, nên chip này đóng luôn vai thiết bị ở đầu bên kia:
//   vai = 0: đầu kia là Gateway ảo, trả ACK cho nút phòng
//   vai = 1: đầu kia là hai nút phòng ảo, gửi tin cho Gateway và phát lại nếu không có ACK
#include "wokwi-api.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { R_FIFO = 0x00, R_OPMODE = 0x01, R_FIFO_PTR = 0x0D, R_TX_BASE = 0x0E, R_RX_BASE = 0x0F, R_RX_CUR = 0x10,
       R_IRQ_MASK = 0x11, R_IRQ = 0x12, R_RX_NB = 0x13, R_SNR = 0x19, R_RSSI = 0x1A, R_CFG1 = 0x1D, R_CFG2 = 0x1E,
       R_PRE_MSB = 0x20, R_PRE_LSB = 0x21, R_PAYLEN = 0x22, R_CFG3 = 0x26, R_DIO1 = 0x40, R_VER = 0x42 };
enum { IRQ_CAD_DET = 0x01, IRQ_CAD_DONE = 0x04, IRQ_TX_DONE = 0x08, IRQ_HEADER = 0x10, IRQ_RX_DONE = 0x40 };
enum { M_SLEEP = 0, M_STDBY = 1, M_TX = 3, M_RXCONT = 5, M_RXSINGLE = 6, M_CAD = 7 };

#define MS 1000000ULL
#define MA_MANG 0xA7

typedef struct {                     // một nút phòng ảo
  uint8_t ma, muc, loai;
  bool bat, choAck, daAck;
  uint16_t so;
  int lan;
  uint64_t tHan;                     // hết hạn chờ ACK, hoặc lúc phát lần kế tiếp
  uint64_t tNhip;                    // nhịp tim kế tiếp
  uint64_t tTaoTin;
} phong_t;

typedef struct {
  pin_t nss, dio0, rst;
  spi_dev_t spi;
  uint8_t buf[1];
  uint8_t reg[128], fifo[256];
  bool coDiaChi, ghi;
  uint8_t diaChi;
  timer_t tTx, tCad, tKhi, tNhip;
  uint32_t aVai, aGw, aMuc[2], aBat[2], aMat, aRssi;
  bool phatTin;                      // đang có sóng trong không khí (từ đầu bên kia)
  bool nghe;                         // máy thu đã mở từ lúc gói bắt đầu
  uint8_t khi[32];                   // gói đang bay tới
  int daiKhi;
  phong_t p[2];
  int dangPhat;                      // nút ảo đang phát, -1 nếu không
  uint32_t rng;
} chip_t;

static uint32_t nn(chip_t *c, uint32_t n) { c->rng = c->rng * 1664525u + 1013904223u; return (c->rng >> 8) % n; }
static bool mat(chip_t *c) { return nn(c, 100) < attr_read(c->aMat); }
static uint32_t msNow(void) { return (uint32_t)(get_sim_nanos() / MS); }

static uint16_t crc16(const uint8_t *d, int n) {
  uint16_t k = 0xFFFF;
  while (n--) {
    k ^= (uint16_t)(*d++) << 8;
    for (int i = 0; i < 8; i++) k = (k & 0x8000) ? (uint16_t)((k << 1) ^ 0x1021) : (uint16_t)(k << 1);
  }
  return k;
}

// Thời gian phát theo công thức trong datasheet, tính từ chính các thanh ghi đang cài
static double thoiGianPhatUs(chip_t *c, int pl) {
  static const double BW[10] = {7800, 10400, 15600, 20800, 31250, 41700, 62500, 125000, 250000, 500000};
  int bw = c->reg[R_CFG1] >> 4, cr = (c->reg[R_CFG1] >> 1) & 7, ih = c->reg[R_CFG1] & 1;
  int sf = c->reg[R_CFG2] >> 4, crc = (c->reg[R_CFG2] >> 2) & 1, de = (c->reg[R_CFG3] >> 3) & 1;
  int pre = (c->reg[R_PRE_MSB] << 8) | c->reg[R_PRE_LSB];
  double ts = pow(2, sf) / BW[bw > 9 ? 9 : bw] * 1e6;
  double n = ceil((8.0 * pl - 4 * sf + 28 + 16 * crc - 20 * ih) / (4.0 * (sf - 2 * de))) * (cr + 4);
  return (pre + 4.25 + 8 + (n > 0 ? n : 0)) * ts;
}

static int cheDo(chip_t *c) { return c->reg[R_OPMODE] & 7; }

static void capNhatDio(chip_t *c) {
  uint8_t f = c->reg[R_IRQ] & ~c->reg[R_IRQ_MASK], map = c->reg[R_DIO1] >> 6;
  bool v = map == 0 ? (f & IRQ_RX_DONE) : map == 1 ? (f & IRQ_TX_DONE) : map == 2 ? (f & IRQ_CAD_DONE) : false;
  pin_write(c->dio0, v ? HIGH : LOW);
}

static void datLai(chip_t *c) {
  memset(c->reg, 0, sizeof c->reg);
  c->reg[R_OPMODE] = 0x09;
  c->reg[0x06] = 0x6C; c->reg[0x07] = 0x80;
  c->reg[0x09] = 0x4F; c->reg[0x0A] = 0x09; c->reg[0x0B] = 0x2B; c->reg[0x0C] = 0x20;
  c->reg[R_TX_BASE] = 0x80;
  c->reg[R_CFG1] = 0x72; c->reg[R_CFG2] = 0x70; c->reg[R_PRE_LSB] = 0x08; c->reg[R_PAYLEN] = 0x01;
  c->reg[0x1F] = 0x64; c->reg[0x23] = 0xFF; c->reg[0x31] = 0xC3; c->reg[0x37] = 0x0A; c->reg[0x39] = 0x12;
  c->reg[R_VER] = 0x12; c->reg[0x4D] = 0x84;
  timer_stop(c->tTx);
  timer_stop(c->tCad);
  capNhatDio(c);
}

// ---------------------------------------------------------------- Sóng từ đầu bên kia bay tới
static void batDauKhi(chip_t *c, const uint8_t *g, int n, uint32_t treUs) {
  memcpy(c->khi, g, n);
  c->daiKhi = n;
  c->phatTin = true;
  c->nghe = true;                    // xét lại ở cuối gói; mở máy thu muộn vài ms vẫn bắt được preamble
  timer_start(c->tKhi, treUs + (uint32_t)thoiGianPhatUs(c, n), false);
}

static void xongKhi(void *u) {
  chip_t *c = u;
  c->phatTin = false;
  int m = cheDo(c);
  if (c->dangPhat >= 0) {            // nút ảo phát xong: bắt đầu chờ ACK
    phong_t *p = &c->p[c->dangPhat];
    p->tHan = get_sim_nanos() + 400 * MS;
    p->choAck = true;
    c->dangPhat = -1;
  }
  if (m != M_RXCONT && m != M_RXSINGLE) { printf("[song] %u ms: may thu cua ESP32 dang tat, bo lo goi\n", msNow()); return; }
  if (mat(c)) { printf("[song] %u ms: MAT GOI tren duong toi ESP32\n", msNow()); return; }
  uint8_t cho = c->reg[R_RX_BASE];
  for (int i = 0; i < c->daiKhi; i++) c->fifo[(uint8_t)(cho + i)] = c->khi[i];
  c->reg[R_RX_CUR] = cho;
  c->reg[R_RX_NB] = c->daiKhi;
  c->reg[R_SNR] = (uint8_t)(8 * 4);                               // SNR 8 dB
  c->reg[R_RSSI] = (uint8_t)(164 + (int32_t)attr_read(c->aRssi) * -1);
  c->reg[R_IRQ] |= IRQ_RX_DONE | IRQ_HEADER;
  if (m == M_RXSINGLE) c->reg[R_OPMODE] = (c->reg[R_OPMODE] & ~7) | M_STDBY;
  capNhatDio(c);
}

// ---------------------------------------------------------------- Nút phòng ảo (vai = 1)
static void dongGoiPhong(phong_t *p, uint8_t *b) {
  static const int16_t T[4] = {2840, 2860, 2930, 6120};           // 0,01 °C
  static const int8_t X1[4] = {1, 2, 3, 80};                      // 0,1 °C/phút
  static const uint16_t KHI[4] = {3, 80, 40, 150}, KHOI[4] = {15, 20, 350, 2000};
  static const uint8_t Z[4] = {10, 35, 66, 96};
  b[0] = 1; b[1] = MA_MANG; b[2] = p->ma; b[3] = 0; b[4] = p->loai;
  b[5] = p->so & 0xFF; b[6] = p->so >> 8; b[7] = p->muc; b[8] = 0;
  b[9] = T[p->muc] & 0xFF; b[10] = T[p->muc] >> 8; b[11] = (uint8_t)X1[p->muc];
  b[12] = KHI[p->muc] & 0xFF; b[13] = KHI[p->muc] >> 8; b[14] = KHOI[p->muc] & 0xFF; b[15] = KHOI[p->muc] >> 8;
  b[16] = Z[p->muc]; b[17] = (uint8_t)-72;
  uint16_t k = crc16(b, 18);
  b[18] = k & 0xFF; b[19] = k >> 8;
}

static void tinMoi(chip_t *c, phong_t *p, uint8_t loai) {
  p->so++; p->loai = loai; p->lan = 0; p->choAck = false; p->daAck = false;
  p->tHan = p->tTaoTin = get_sim_nanos();
  p->tNhip = p->tTaoTin + (30000 + nn(c, 2000)) * MS;
}

static void nhip(void *u) {          // chạy mỗi 10 ms
  chip_t *c = u;
  if (attr_read(c->aVai) != 1) return;
  uint64_t t = get_sim_nanos();
  for (int i = 0; i < 2; i++) {
    phong_t *p = &c->p[i];
    bool bat = attr_read(c->aBat[i]) != 0;
    uint8_t muc = attr_read(c->aMuc[i]) & 3;
    if (bat && !p->bat) {
      p->bat = true; p->muc = muc; p->so = nn(c, 60000);
      printf("[phong %d ao] bat nguon\n", p->ma);
      tinMoi(c, p, muc >= 2 ? 3 : 1);
    } else if (!bat && p->bat) {
      p->bat = false;
      printf("[phong %d ao] tat nguon tai %u ms\n", p->ma, msNow());
    }
    if (!p->bat || c->dangPhat == i) continue;
    if (muc != p->muc) {
      printf("[phong %d ao] doi muc %d -> %d tai %u ms\n", p->ma, p->muc, muc, msNow());
      p->muc = muc;
      tinMoi(c, p, 3);
    } else if (p->daAck && t >= p->tNhip) tinMoi(c, p, p->muc >= 2 ? 3 : 2);
    if (p->daAck || t < p->tHan) continue;
    if (p->choAck) {                 // hết 400 ms mà chưa có ACK
      p->choAck = false;
      if (p->lan >= 5) {
        printf("[phong %d ao] KHONG co ACK sau 5 lan, tin so %u\n", p->ma, p->so);
        p->daAck = true;             // chờ nhịp sau
        p->tNhip = t + (p->muc >= 2 ? 10000 : 30000) * MS;
        continue;
      }
      p->tHan = t + (50 + nn(c, 200)) * MS;
      continue;
    }
    if (c->phatTin || cheDo(c) == M_TX) { p->tHan = t + (30 + nn(c, 120)) * MS; continue; }   // kênh bận
    uint8_t b[20];
    dongGoiPhong(p, b);
    p->lan++;
    c->dangPhat = i;
    if (p->lan > 1) printf("[phong %d ao] phat lai lan %d, tin so %u\n", p->ma, p->lan, p->so);
    batDauKhi(c, b, 20, 0);
  }
}

// ---------------------------------------------------------------- ESP32 phát xong một gói
static void xongTx(void *u) {
  chip_t *c = u;
  static const char *TEN[5] = {"?", "khoi dong", "nhip tim", "CANH BAO", "goi do"};
  uint8_t b[32];
  int n = c->reg[R_PAYLEN];
  if (n > 32) n = 32;
  for (int i = 0; i < n; i++) b[i] = c->fifo[(uint8_t)(c->reg[R_TX_BASE] + i)];
  c->reg[R_OPMODE] = (c->reg[R_OPMODE] & ~7) | M_STDBY;
  c->reg[R_IRQ] |= IRQ_TX_DONE;
  capNhatDio(c);

  if (attr_read(c->aVai) == 0) {     // nút phòng vừa phát
    if (n != 20 || b[1] != MA_MANG || crc16(b, 18) != (b[18] | (b[19] << 8))) { printf("[song] goi SAI dinh dang, %d byte\n", n); return; }
    uint16_t so = b[5] | (b[6] << 8);
    int16_t T = (int16_t)(b[9] | (b[10] << 8));
    printf("[song] %u ms: Phong %d gui %s so %u, muc %d, z=%d, khi +%d%%, khoi +%d mV, T=", msNow(), b[2], TEN[b[4] > 4 ? 0 : b[4]], so, b[7],
           b[16], b[12] | (b[13] << 8), b[14] | (b[15] << 8));
    if (T == INT16_MIN) printf("loi"); else printf("%d.%02d", T / 100, abs(T % 100));
    if (!attr_read(c->aGw)) { printf(" -> Gateway tat\n"); return; }
    if (mat(c)) { printf(" -> MAT GOI\n"); return; }
    printf(" -> Gateway tra ACK\n");
    uint8_t a[8] = {1, MA_MANG, 0, b[2], 0x80, b[5], b[6], (uint8_t)(b[7] >= 2 ? 1 : 0)};
    c->dangPhat = -1;
    batDauKhi(c, a, 8, 5000);
  } else {                           // Gateway vừa phát ACK
    if (n != 8 || b[1] != MA_MANG || b[4] != 0x80 || b[3] < 1 || b[3] > 2) { printf("[song] ACK SAI dinh dang\n"); return; }
    phong_t *p = &c->p[b[3] - 1];
    uint16_t so = b[5] | (b[6] << 8);
    if (mat(c)) { printf("[song] %u ms: MAT ACK toi phong %d\n", msNow(), b[3]); return; }
    if (p->choAck && so == p->so) {
      p->choAck = false;
      p->daAck = true;
      printf("[phong %d ao] nhan ACK so %u sau %u ms ke tu luc tao tin\n", p->ma, so, (uint32_t)((get_sim_nanos() - p->tTaoTin) / MS));
    }
  }
}

static void xongCad(void *u) {
  chip_t *c = u;
  c->reg[R_OPMODE] = (c->reg[R_OPMODE] & ~7) | M_STDBY;
  c->reg[R_IRQ] |= IRQ_CAD_DONE | (c->phatTin ? IRQ_CAD_DET : 0);
  capNhatDio(c);
}

// ---------------------------------------------------------------- SPI
static uint8_t docReg(chip_t *c, uint8_t a) {
  if (a == R_FIFO) return c->fifo[c->reg[R_FIFO_PTR]++];
  return c->reg[a];
}

static void ghiReg(chip_t *c, uint8_t a, uint8_t v) {
  switch (a) {
    case R_FIFO: c->fifo[c->reg[R_FIFO_PTR]++] = v; return;
    case R_IRQ: c->reg[R_IRQ] &= ~v; capNhatDio(c); return;       // ghi 1 để xóa cờ
    case R_VER: case R_RX_CUR: case R_RX_NB: case R_SNR: case R_RSSI: return;
    case R_OPMODE: {
      int cu = c->reg[R_OPMODE] & 7, moi = v & 7;
      if (cu != M_SLEEP) v = (v & 0x7F) | (c->reg[R_OPMODE] & 0x80);   // chỉ đổi LoRa/FSK khi đang ngủ
      c->reg[R_OPMODE] = v;
      if (moi == cu) return;
      timer_stop(c->tTx);
      timer_stop(c->tCad);
      if (moi == M_TX) timer_start(c->tTx, (uint32_t)thoiGianPhatUs(c, c->reg[R_PAYLEN]), false);
      if (moi == M_CAD) timer_start(c->tCad, (uint32_t)(pow(2, c->reg[R_CFG2] >> 4) / 125000.0 * 1e6 * 1.9), false);
      return;
    }
    default: c->reg[a] = v;
  }
  if (a == R_DIO1 || a == R_IRQ_MASK) capNhatDio(c);
}

static void xongSpi(void *u, uint8_t *b, uint32_t n) {
  chip_t *c = u;
  if (n == 0 || pin_read(c->nss) == HIGH) return;
  if (!c->coDiaChi) {
    c->coDiaChi = true;
    c->ghi = b[0] & 0x80;
    c->diaChi = b[0] & 0x7F;
  } else {
    if (c->ghi) ghiReg(c, c->diaChi, b[0]);
    if (c->diaChi != R_FIFO) c->diaChi = (c->diaChi + 1) & 0x7F;
  }
  b[0] = c->ghi ? 0 : docReg(c, c->diaChi);
  spi_start(c->spi, c->buf, 1);
}

static void doiNss(void *u, pin_t pin, uint32_t v) {
  chip_t *c = u;
  (void)pin;
  if (v == LOW) {
    c->coDiaChi = false;
    c->buf[0] = 0;
    spi_start(c->spi, c->buf, 1);
  } else {
    // Byte đọc trước nhưng chưa truyền ra: trả lại con trỏ FIFO
    if (c->coDiaChi && !c->ghi && c->diaChi == R_FIFO) c->reg[R_FIFO_PTR]--;
    c->coDiaChi = false;
    spi_stop(c->spi);
  }
}

static void doiRst(void *u, pin_t pin, uint32_t v) {
  (void)pin;
  if (v == LOW) datLai(u);
}

void chip_init(void) {
  chip_t *c = calloc(1, sizeof(chip_t));
  c->nss = pin_init("NSS", INPUT_PULLUP);
  c->rst = pin_init("RST", INPUT_PULLUP);
  c->dio0 = pin_init("DIO0", OUTPUT_LOW);
  c->aVai = attr_init("vai", 0);
  c->aGw = attr_init("gatewayBat", 1);
  c->aMuc[0] = attr_init("muc1", 0);
  c->aMuc[1] = attr_init("muc2", 0);
  c->aBat[0] = attr_init("bat1", 1);
  c->aBat[1] = attr_init("bat2", 1);
  c->aMat = attr_init("matGoi", 0);
  c->aRssi = attr_init("suyHao", 72);        // RSSI = -72 dBm
  c->p[0].ma = 1;
  c->p[1].ma = 2;
  c->dangPhat = -1;
  c->rng = 20261222;
  const spi_config_t s = {.user_data = c, .sck = pin_init("SCK", INPUT), .mosi = pin_init("MOSI", INPUT), .miso = pin_init("MISO", INPUT), .mode = 0, .done = xongSpi};
  c->spi = spi_init(&s);
  const timer_config_t a = {.user_data = c, .callback = xongTx}, b = {.user_data = c, .callback = xongCad}, d = {.user_data = c, .callback = xongKhi}, e = {.user_data = c, .callback = nhip};
  c->tTx = timer_init(&a);
  c->tCad = timer_init(&b);
  c->tKhi = timer_init(&d);
  c->tNhip = timer_init(&e);
  datLai(c);
  const pin_watch_config_t w1 = {.user_data = c, .edge = BOTH, .pin_change = doiNss}, w2 = {.user_data = c, .edge = BOTH, .pin_change = doiRst};
  pin_watch(c->nss, &w1);
  pin_watch(c->rst, &w2);
  // Phòng ảo bật sau 2 s để Gateway kịp khởi động
  timer_start(c->tNhip, 10000, true);
  printf("[song] SX1278 mo phong, vai %s\n", attr_read(c->aVai) == 1 ? "hai nut phong ao" : "Gateway ao");
}
