#ifndef DEBUG_LED_H
#define DEBUG_LED_H

typedef struct LED {
  int pin;
  int state;
} LED;

void init_led(LED *led);
void delete_led(LED *led);
void toggle_led(LED *led);
LED *new_led(int pin);

#endif
