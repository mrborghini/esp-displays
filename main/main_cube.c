// main.c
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

typedef struct {
  double x, y, z;
} Vec3;

typedef struct {
  int x, y;
} Vec2;

// Simple projection
Vec2 project(Vec3 v) {
  Vec2 p;
  float scale = 20.0;   // cube size
  float distance = 3.0; // distance from viewer
  p.x = (int)((v.x / (v.z + distance)) * scale + (double)OLED_WIDTH / 2);
  p.y = (int)((v.y / (v.z + distance)) * scale + (double)OLED_HEIGHT / 2);
  return p;
}

// Draw a line between two 2D points
void draw_line(OLED *oled, Vec2 a, Vec2 b) {
  int dx = abs(b.x - a.x);
  int dy = abs(b.y - a.y);
  int sx = a.x < b.x ? 1 : -1;
  int sy = a.y < b.y ? 1 : -1;
  int err = dx - dy;

  int x = a.x, y = a.y;
  while (1) {
    write_pixel(oled, x, y, 1);
    if (x == b.x && y == b.y)
      break;
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      x += sx;
    }
    if (e2 < dx) {
      err += dx;
      y += sy;
    }
  }
}

Vec3 rotate(Vec3 v, float ax, float ay, float az) {
  // rotate X
  float cy = cosf(ax), sy = sinf(ax);
  float y = v.y * cy - v.z * sy;
  float z = v.y * sy + v.z * cy;
  v.y = y;
  v.z = z;

  // rotate Y
  float cx = cosf(ay), sx = sinf(ay);
  float x = v.x * cx + v.z * sx;
  z = -v.x * sx + v.z * cx;
  v.x = x;
  v.z = z;

  // rotate Z
  float cz = cosf(az), sz = sinf(az);
  x = v.x * cz - v.y * sz;
  y = v.x * sz + v.y * cz;
  v.x = x;
  v.y = y;

  return v;
}

void fill_triangle(OLED *oled, Vec2 v0, Vec2 v1, Vec2 v2) {
  if (v1.y < v0.y) {
    Vec2 t = v0;
    v0 = v1;
    v1 = t;
  }
  if (v2.y < v0.y) {
    Vec2 t = v0;
    v0 = v2;
    v2 = t;
  }
  if (v2.y < v1.y) {
    Vec2 t = v1;
    v1 = v2;
    v2 = t;
  }

  float invslope1 = (v1.y - v0.y) ? (float)(v1.x - v0.x) / (v1.y - v0.y) : 0;
  float invslope2 = (v2.y - v0.y) ? (float)(v2.x - v0.x) / (v2.y - v0.y) : 0;

  float curx1 = v0.x;
  float curx2 = v0.x;

  for (int y = v0.y; y <= v1.y; y++) {
    draw_line(oled, (Vec2){curx1, y}, (Vec2){curx2, y});
    curx1 += invslope1;
    curx2 += invslope2;
  }

  invslope1 = (v2.y - v1.y) ? (float)(v2.x - v1.x) / (v2.y - v1.y) : 0;
  curx1 = v1.x;

  for (int y = v1.y; y <= v2.y; y++) {
    draw_line(oled, (Vec2){curx1, y}, (Vec2){curx2, y});
    curx1 += invslope1;
    curx2 += invslope2;
  }
}

void app_main(void) {
  OLED *oled = new_oled(OLED_WIDTH, OLED_HEIGHT);
  oled_init(oled, I2C_MASTER_SCL_IO, I2C_MASTER_SDA_IO);

  Vec3 cube[8] = {
      {-1.5, -1.5, -1.5}, {1.5, -1.5, -1.5}, {1.5, 1.5, -1.5}, {-1.5, 1.5, -1.5},
      {-1.5, -1.5, 1.5},  {1.5, -1.5, 1.5},  {1.5, 1.5, 1.5},  {-1.5, 1.5, 1.5},
  };

  int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                      {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

  float ax = 0, ay = 0, az = 0;

  while (1) {
    oled_clear(oled);
    // oled_printf(oled, "Spinning cube\ntest ()");

    Vec3 rotated[8];
    for (int i = 0; i < 8; i++) {
      Vec3 v = cube[i];

      // X rotation
      float cx = cosf(ax), sx = sinf(ax);
      float y = v.y * cx - v.z * sx;
      float z = v.y * sx + v.z * cx;
      v.y = y;
      v.z = z;

      // Y rotation
      float cy = cosf(ay), sy = sinf(ay);
      float x = v.x * cy + v.z * sy;
      z = -v.x * sy + v.z * cy;
      v.x = x;
      v.z = z;

      // Z rotation
      float cz = cosf(az), sz = sinf(az);
      x = v.x * cz - v.y * sz;
      y = v.x * sz + v.y * cz;
      v.x = x;
      v.y = y;

      rotated[i] = v;
    }

    Vec2 projected[8];
    for (int i = 0; i < 8; i++)
      projected[i] = project(rotated[i]);

    for (int i = 0; i < 12; i++) {
      draw_line(oled, projected[edges[i][0]], projected[edges[i][1]]);
    }

    draw(oled);

    ax += 0.025f;
    ay += 0.035f;
    az += 0.015f;

    vTaskDelay(pdMS_TO_TICKS(40));
  }
}
