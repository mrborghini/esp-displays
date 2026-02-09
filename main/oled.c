// oled.c
#include "oled.h"
#include "driver/i2c.h"
#include "font8x8.h"
#include <stdlib.h>
#include <string.h>

#define OLED_ADDR 0x3C
#define SSD1306_COMMAND 0x00
#define SSD1306_DATA 0x40
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 400000
#define CHAR_WIDTH 8
#define CHAR_HEIGHT 8

OLED *new_oled(int width, int height) {
  OLED *oled = malloc(sizeof(OLED));
  if (!oled)
    return NULL;
  oled->i2c_num = I2C_MASTER_NUM;
  oled->addr = OLED_ADDR;
  oled->width = width;
  oled->height = height;
  Cursor cursor = {0, 0};
  oled->cursor = cursor;
  memset(oled->buffer, 0, sizeof(oled->buffer));
  return oled;
}

static void i2c_write_byte(OLED *oled, uint8_t control, uint8_t data) {
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (oled->addr << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, control, true);
  i2c_master_write_byte(cmd, data, true);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(oled->i2c_num, cmd, 1000 / portTICK_PERIOD_MS);
  i2c_cmd_link_delete(cmd);
}

void i2c_master_init(int scl_pin, int sda_pin) {
  i2c_config_t conf = {.mode = I2C_MODE_MASTER,
                       .sda_io_num = sda_pin,
                       .sda_pullup_en = GPIO_PULLUP_ENABLE,
                       .scl_io_num = scl_pin,
                       .scl_pullup_en = GPIO_PULLUP_ENABLE,
                       .master.clk_speed = I2C_MASTER_FREQ_HZ};
  i2c_param_config(I2C_MASTER_NUM, &conf);
  i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

void oled_init(OLED *oled, int scl_pin, int sda_pin) {
  i2c_master_init(scl_pin, sda_pin);
  static const uint8_t init_seq[] = {
      0xAE,       // Display OFF
      0xD5, 0x80, // Set display clock divide ratio / oscillator frequency
      0xA8, 0x3F, // Set multiplex ratio (1 to 64)
      0xD3, 0x00, // Set display offset
      0x40,       // Set start line to 0
      0x8D, 0x14, // Charge pump: ON
      0x20, 0x00, // Memory addressing mode: horizontal
      0xA1,       // Segment remap
      0xC8,       // COM output scan direction
      0xDA, 0x12, // COM pins hardware configuration
      0x81, 0x01, // Contrast
      0xD9, 0xF1, // Pre-charge period
      0xDB, 0x40, // VCOMH deselect level
      0xA4,       // Entire display ON from RAM
      0xA6,       // Normal display (not inverted)
      0xAF        // Display ON
  };

  for (size_t i = 0; i < sizeof(init_seq); i++) {
    i2c_write_byte(oled, SSD1306_COMMAND, init_seq[i]);
  }
}

void write_pixel(OLED *oled, int x, int y, int value) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64)
    return;
  int byte_index = x + (y / 8) * 128;
  if (value)
    oled->buffer[byte_index] |= (1 << (y % 8));
  else
    oled->buffer[byte_index] &= ~(1 << (y % 8));
}

void draw(OLED *oled) {
  for (int page = 0; page < 8; page++) {
    i2c_write_byte(oled, SSD1306_COMMAND, 0xB0 + page); // Set page
    i2c_write_byte(oled, SSD1306_COMMAND, 0x00);        // Low col
    i2c_write_byte(oled, SSD1306_COMMAND, 0x10);        // High col

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (oled->addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, SSD1306_DATA, true);
    i2c_master_write(cmd, oled->buffer + page * 128, 128, true);
    i2c_master_stop(cmd);
    i2c_master_cmd_begin(oled->i2c_num, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
  }
}

void oled_clear(OLED *oled) {
  oled->cursor.x = 0;
  oled->cursor.y = 0;
  for (int i = 0; i < oled->width; i++) {
    for (int j = 0; j < oled->height; j++) {
      write_pixel(oled, i, j, 0);
    }
  }
}

const uint8_t *font8x8_lookup(char c) {
  for (size_t i = 0; i < sizeof(font8x8) / sizeof(FontChar); i++) {
    if (font8x8[i].c == c)
      return font8x8[i].glyph;
  }
  return NULL; // unsupported char
}

void draw_char(OLED *oled, char c, int x, int y) {
  const uint8_t *glyph = font8x8_lookup(c);
  if (!glyph)
    return;

  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      if (glyph[row] & (1 << (7 - col)))
        write_pixel(oled, x + col, y + row, 1);
    }
  }
}

void draw_string(OLED *oled, const char *s, int x, int y) {
  int cursor_x = x;

  while (*s) {
    draw_char(oled, *s, cursor_x, y);
    cursor_x += 8; // 8px per glyph
    s++;
  }
}

void oled_printf(OLED *oled, const char *s) {
  while (*s) {
    if (*s == '\n') {
      oled->cursor.x = 0;
      oled->cursor.y += CHAR_HEIGHT;
    } else if (*s == '\r') {
      oled->cursor.x = 0; // just move to start of line
    } else {
      // draw the character at current cursor
      draw_char(oled, *s, oled->cursor.x, oled->cursor.y);
      oled->cursor.x += CHAR_WIDTH;

      // automatic wrap if reaching the edge
      if (oled->cursor.x + CHAR_WIDTH > oled->width) {
        oled->cursor.x = 0;
        oled->cursor.y += CHAR_HEIGHT;
      }
    }

    // scroll or clamp at bottom
    if (oled->cursor.y + CHAR_HEIGHT > oled->height) {
      oled->cursor.y = 0; // simple wrap to top, or implement scrolling
    }

    s++;
  }
}
