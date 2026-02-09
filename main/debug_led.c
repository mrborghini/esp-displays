#include "debug_led.h"
#include "driver/gpio.h"
#include "hal/gpio_types.h"
#include <stdlib.h>

void toggle_led(LED *led) {
  led->state = !led->state;
  gpio_set_level(led->pin, led->state);
}

LED *new_led(int pin) {
  LED *led = (LED *)malloc(sizeof(LED));
  if (!led)
    return NULL;
  led->pin = pin;
  led->state = 0;
  init_led(led);
  return led;
}

void init_led(LED *led) {
  gpio_reset_pin(led->pin);
  gpio_set_direction(led->pin, GPIO_MODE_OUTPUT);
}

void delete_led(LED* led) {
    free(led);
}
