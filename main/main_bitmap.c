// main.c
#include "bitmap.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "oled.h"
#include <math.h>
#include <stdio.h>

#define I2C_MASTER_SCL_IO 27
#define I2C_MASTER_SDA_IO 26
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define TOP_BAR_HEIGHT 16

void app_main(void) {
  OLED *oled = new_oled(OLED_WIDTH, OLED_HEIGHT);
  oled_init(oled, I2C_MASTER_SCL_IO, I2C_MASTER_SDA_IO);
  for (int row = 0; row < bitmap.height; row++) {
      for (int col = 0; col < bitmap.width; col++) {
          int byte_index = (row * ((bitmap.width + 7) / 8)) + (col / 8);
          int bit_index = 7 - (col % 8); // MSB first
          int pixel = (bitmap.data[byte_index] >> bit_index) & 1;
          write_pixel(oled, col, row, pixel); // x = col, y = row
      }
  }


  draw(oled);
  vTaskDelay(pdMS_TO_TICKS(40));
}
