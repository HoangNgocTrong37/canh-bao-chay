// mq2.chip.c - Mô phỏng module MQ-2 cho Wokwi, gồm luôn cầu phân áp 15k/10k ở ngõ AO.
// Linh kiện MQ-2 có sẵn của Wokwi luôn bắt đầu ở 400 ppm (AO khoảng 3,4 V), không còn khoảng để tăng.
#include "wokwi-api.h"
#include <stdlib.h>

typedef struct { pin_t ao; uint32_t aKhi, aNen, rng; } chip_t;

// ADC của ESP32 trong Wokwi đọc ra khoảng 0,139 + 0,6906 x điện áp thật (đo ngày 22/12/2026).
// Bù trước ở đây để chương trình đọc đúng giá trị đặt trên thanh trượt. Mạch thật không cần bước này.
static float buAdc(float v) {
  v = (v - 0.139f) / 0.6906f;
  return v < 0 ? 0 : v > 3.3f ? 3.3f : v;
}

static void chay(void *u) {
  chip_t *c = u;
  c->rng = c->rng * 1664525u + 1013904223u;
  float nhieu = ((float)((c->rng >> 8) % 2001) - 1000) / 1000.0f;          // -1 .. 1
  float v = attr_read_float(c->aNen) * (1 + attr_read_float(c->aKhi) / 100) + 0.02f * nhieu;
  if (v > 5) v = 5;
  pin_dac_write(c->ao, buAdc(v * 10 / (15 + 10)));
}

void chip_init(void) {
  chip_t *c = calloc(1, sizeof(chip_t));
  c->ao = pin_init("AO_CHIA", ANALOG);
  c->aKhi = attr_init_float("khi", 0);
  c->aNen = attr_init_float("nen", 1.0f);          // V, điện áp AO trong không khí sạch
  c->rng = 2;
  const timer_config_t t = {.user_data = c, .callback = chay};
  timer_start(timer_init(&t), 2000, true);
}
