#ifndef OLED_H
#define OLED_H

#include <stdint.h>
#include <sys/types.h>

typedef struct Cursor {
  int x;
  int y;
} Cursor;

typedef struct OLED {
  int i2c_num;                  // I2C bus number
  uint8_t addr;                 // I2C address (usually 0x3C)
  uint8_t buffer[128 * 64 / 8]; // 128x64 pixels, 1 bit per pixel
  int height;
  int width;
  Cursor cursor;
} OLED;

OLED *new_oled(int width, int height);
void oled_init(OLED *oled, int scl_pin, int sda_pin);
void write_pixel(OLED *oled, int x, int y, int value);
void draw(OLED *oled);
void oled_clear(OLED *oled);
void draw_char(OLED *oled, char c, int x, int y);
void draw_string(OLED *oled, const char *s, int x, int y);
void oled_printf(OLED *oled, const char *s);

#endif
