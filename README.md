# SSD1306 OLED Driver for ESP-IDF

A lightweight I2C driver for the SSD1306 128×32 OLED display, written in C for the ESP-IDF framework. Includes a framebuffer-based rendering pipeline and a 2D graphics library with pixel, line, shape, text, and bitmap drawing primitives.

---

## Features

- I2C communication via ESP-IDF's `i2c_master` API
- Framebuffer with dirty-page tracking for efficient partial flushes
- Graphics primitives: pixels, lines, circles, polygons, bitmaps
- Text rendering with a built-in 5×8 font at 1× and 2× scale
- Minimal dependencies

---

## Hardware

| Display Pin | ESP32 Pin (example) |
| ----------- | ------------------- |
| VCC         | 3.3 V               |
| GND         | GND                 |
| SDA         | GPIO 21             |
| SCL         | GPIO 22             |

The I2C address is configured via the `ADDR` macro in `ssd1306.h` (default `0x3C`).

---

## Getting Started

### 1. Initialize I2C

Configure and install the I2C master driver before calling any display function:

```c
i2c_config_t conf = {
    .mode             = I2C_MODE_MASTER,
    .sda_io_num       = GPIO_NUM_21,
    .scl_io_num       = GPIO_NUM_22,
    .sda_pullup_en    = GPIO_PULLUP_ENABLE,
    .scl_pullup_en    = GPIO_PULLUP_ENABLE,
    .master.clk_speed = 400000,
};
i2c_param_config(I2C_NUM_0, &conf);
i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
```

### 2. Initialize the Display

```c
struct ssd1306_t display;
init_display(&display, I2C_NUM_0, 128, 32);
```

### 3. Draw and Flush

All drawing functions write into the in-memory framebuffer. Call `flush()` to push only the modified pages to the display.

```c
draw_pixel(10, 10, 1, &display);
write_string(0, 0, "Hello!", 1, &display);
flush(&display);
```

---

## API Reference

### Display (`ssd1306.h`)

```c
// Probe the display over I2C — returns ESP_OK if it ACKs
esp_err_t test_display(i2c_port_t i2c_num);

// Send the initialization sequence and turn the display on
esp_err_t init_display(struct ssd1306_t *display,
                        i2c_port_t i2c_num,
                        uint8_t width, uint8_t height);

// Write all-zero bytes to every page on the physical display
esp_err_t clear_display(struct ssd1306_t *display);

// Zero the framebuffer without touching the display
void clear_frame_buffer(struct ssd1306_t *display);

// Push only modified pages from the framebuffer to the display
esp_err_t flush(struct ssd1306_t *display);
```

### Graphics (`graphics.h`)

```c
// Set or clear a single pixel (color: 1 = on, 0 = off)
void draw_pixel(uint8_t x, uint8_t y, uint8_t color,
                struct ssd1306_t *display);

// Draw a line between two points using Bresenham's algorithm
void draw_line_p_p(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                   struct ssd1306_t *display);

// Draw the outline of a circle
void draw_circle(uint8_t c_x, uint8_t c_y, uint8_t r,
                 struct ssd1306_t *display);

// Draw a closed polygon from a flat vertex array [x0,y0, x1,y1, ...]
// `size` is the total number of int16_t values (2 × number of vertices)
void draw_shape(int16_t *vertices, int16_t size,
                struct ssd1306_t *display);

// Draw a single ASCII character (font_size: 1 = 5×8, 2 = 10×16)
void draw_char(int16_t x, int16_t y, char c, uint16_t font_size,
               struct ssd1306_t *display);

// Draw a null-terminated string; stops at the right edge of the display
void write_string(int16_t x, int16_t y, char *str, uint16_t font_size,
                  struct ssd1306_t *display);

// Draw a column-major 1-bit bitmap (same format as Adafruit GFX bitmaps)
void draw_bitmap(int16_t x, int16_t y, const uint8_t *bitmap,
                 uint8_t w, uint8_t h, struct ssd1306_t *display);
```

---

## Usage Example

```c
#include "ssd1306.h"
#include "graphics.h"

void app_main(void) {
    // ... I2C init omitted for brevity ...

    struct ssd1306_t display;
    init_display(&display, I2C_NUM_0, 128, 32);
    clear_display(&display);

    // Draw a title string
    write_string(0, 0, "ESP32 OLED", 1, &display);

    // Draw a box outline
    int16_t box[] = {90, 2, 126, 2, 126, 30, 90, 30};
    draw_shape(box, 8, &display);

    // Draw a circle inside the box
    draw_circle(108, 16, 10, &display);

    flush(&display);
}
```

---

## Notes

- The driver targets a **128×32** display. The init sequence sets multiplex ratio `0x1F` (32 rows) and COM pin config `0x02`. For a 128×64 panel change those two bytes (`0xA8, 0x3F` and `0xDA, 0x12`) and update the page loop bounds in `flush` / `clear_display`.
- `flush()` uses a bitmask (`pages_modified`) to skip unchanged pages, reducing I2C traffic. The mask is **not** cleared after a flush — call `clear_frame_buffer()` or re-draw over pixels to reset it.
- `draw_char` supports printable ASCII (32–126). Characters outside this range are silently ignored.
- `draw_shape` expects an even-length flat array of `int16_t` coordinates. The polygon is always closed (last vertex connects back to the first).

---
