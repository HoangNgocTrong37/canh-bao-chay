// gp2y1010.chip.c - Mô phỏng cảm biến bụi/khói GP2Y1010AU0F cho Wokwi
// Gồm luôn transistor S8050 (chân LED mức cao = LED sáng) và cầu phân áp 10k/15k ở ngõ ra,
// vì Wokwi không mô phỏng được điện trở với tín hiệu tương tự.
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  pin_t led, vo;
  uint32_t aKhoi, aNen, aHs, rng;
  timer_t tLen;
  uint64_t t0;
  int dem;
} chip_t;

static float nhieu(chip_t *c) { c->rng = c->rng * 1664525u + 1013904223u; return ((float)((c->rng >> 8) % 2001) - 1000) / 1000.0f; }

// ADC của ESP32 trong Wokwi đọc ra khoảng 0,139 + 0,6906 x điện áp thật (đo ngày 22/12/2026).
// Bù trước ở đây để chương trình đọc đúng giá trị đặt trên thanh trượt. Mạch thật không cần bước này.
static float buAdc(float v) {
  v = (v - 0.139f) / 0.6906f;
  return v < 0 ? 0 : v > 3.3f ? 3.3f : v;
}

// Ngõ ra chỉ có giá trị đúng khoảng 0,2-0,3 ms sau khi LED sáng
static void lenDinh(void *u) {
  chip_t *c = u;
  float v = attr_read_float(c->aNen) + attr_read_float(c->aKhoi);
  if (v > 3.6f) v = 3.6f;                                  // bão hòa
  v += 0.02f * nhieu(c);
  pin_dac_write(c->vo, buAdc(v * 0.6f) * attr_read_float(c->aHs));
}

static void doiLed(void *u, pin_t p, uint32_t v) {
  chip_t *c = u;
  (void)p;
  uint64_t t = get_sim_nanos();
  if (v == HIGH) {
    c->t0 = t;
    timer_start(c->tLen, 200, false);
  } else {
    timer_stop(c->tLen);
    pin_dac_write(c->vo, 0);
    if (c->dem < 3) { c->dem++; printf("[gp2y1010] xung LED rong %u us (yeu cau 320 +/- 20)\n", (uint32_t)((t - c->t0) / 1000)); }
  }
}

void chip_init(void) {
  chip_t *c = calloc(1, sizeof(chip_t));
  c->led = pin_init("LED", INPUT_PULLDOWN);
  c->vo = pin_init("VO_CHIA", ANALOG);
  c->aKhoi = attr_init_float("khoi", 0);
  c->aNen = attr_init_float("nen", 0.9f);
  c->aHs = attr_init_float("heSoAdc", 1);
  c->rng = 1010;
  const timer_config_t t = {.user_data = c, .callback = lenDinh};
  c->tLen = timer_init(&t);
  const pin_watch_config_t w = {.user_data = c, .edge = BOTH, .pin_change = doiLed};
  pin_watch(c->led, &w);
  pin_dac_write(c->vo, 0);
}
