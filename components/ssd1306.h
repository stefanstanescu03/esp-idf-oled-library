#ifndef SSD1306_H
#define SSD1306_H

#include <stdio.h>
#include <string.h>
#include "driver/i2c.h"

#define ADDR 0x3C

struct ssd1306_t {

    i2c_port_t i2c_num;

    uint8_t width;
    uint8_t height;

    uint16_t cmd_size;
	uint16_t data_size;

    uint8_t* cmd;
    uint8_t* data;

	uint8_t frame_buffer[128 * 4];

	uint8_t pages_modified;
};

esp_err_t test_display(i2c_port_t i2c_num);

esp_err_t send_commands(struct ssd1306_t* display);
esp_err_t send_data(struct ssd1306_t* display);

esp_err_t init_display(struct ssd1306_t* display, i2c_port_t i2c_num, uint8_t width, uint8_t height);

esp_err_t clear_display(struct ssd1306_t* display);
void clear_frame_buffer(struct ssd1306_t* display);

esp_err_t flush(struct ssd1306_t* display);

#endif