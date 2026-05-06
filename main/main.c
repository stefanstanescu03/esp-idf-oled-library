#include <stdio.h>
#include "driver/i2c.h"
#include "esp_log.h"

#include "../components/ssd1306.h"
#include "../components/graphics.h"

#define SCL 22
#define SDA 21
#define I2C_MASTER_FREQ_HZ 100000

void i2c_init();

void app_main(void)
{

    i2c_init();

    vTaskDelay(pdMS_TO_TICKS(100));

    esp_err_t err = test_display(I2C_NUM_0);
    if (err == ESP_OK) {
        printf("Device found\n");
    }

    struct ssd1306_t display;

    err = init_display(&display, I2C_NUM_0, 128, 32);
    if (err != ESP_OK) {
        ESP_LOGE("ERR", "initializing: %s", esp_err_to_name(err));
    }

    err = clear_display(&display);
    if (err != ESP_OK) {
        ESP_LOGE("ERR", "cleanning: %s", esp_err_to_name(err));
    }

    clear_frame_buffer(&display);

    int16_t vertices[8] = {
        10, 10,
        10, 30,
        30, 30,
        30, 10
    };

    draw_shape(vertices, 8, &display);

    err = flush(&display);
    if (err != ESP_OK) {
        ESP_LOGE("ERR", "flushing: %s", esp_err_to_name(err));
    }

}

void i2c_init() {

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = SDA,
        .scl_io_num = SCL,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
        .clk_flags = 0,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
    };

    i2c_param_config(I2C_NUM_0, &conf);
    i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
}