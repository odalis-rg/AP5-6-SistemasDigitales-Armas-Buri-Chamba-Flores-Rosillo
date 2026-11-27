
#include "wokwi-api.h"
#include <stdlib.h>

typedef struct {
  pin_t salida;
  uint32_t temperatura;
} chip_state_t;

static void actualizar(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;

  float temperatura = attr_read_float(chip->temperatura);
  float voltaje = temperatura * 0.01f;

  pin_dac_write(chip->salida, voltaje);
}

void chip_init(void) {
  chip_state_t *chip = calloc(1, sizeof(chip_state_t));

  pin_init("VCC", INPUT);
  pin_init("GND", INPUT);

  chip->salida = pin_init("OUT", ANALOG);
  chip->temperatura = attr_init_float("temperature", 25.0);

  const timer_config_t config = {
    .callback = actualizar,
    .user_data = chip
  };

  timer_t timer = timer_init(&config);

  actualizar(chip);
  timer_start(timer, 10000, true);
}
