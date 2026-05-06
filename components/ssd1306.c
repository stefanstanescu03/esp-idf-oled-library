#include "ssd1306.h"

esp_err_t test_display(i2c_port_t i2c_num) {

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);

    esp_err_t err = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);

    return err;
}

esp_err_t send_commands(struct ssd1306_t* display) {

    uint8_t cmd_buff[display->cmd_size + 1];
    cmd_buff[0] = 0x00;

    memcpy(&cmd_buff[1], display->cmd, display->cmd_size);

    i2c_cmd_handle_t cmd_handler = i2c_cmd_link_create();
    i2c_master_start(cmd_handler);
    i2c_master_write_byte(cmd_handler, (ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd_handler, cmd_buff, display->cmd_size + 1, true);
    i2c_master_stop(cmd_handler);

    esp_err_t err = i2c_master_cmd_begin(display->i2c_num, cmd_handler, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd_handler);

    return err;
}

esp_err_t send_data(struct ssd1306_t* display) {

    uint8_t cmd_buff[display->data_size + 1];
    cmd_buff[0] = 0x40;

    memcpy(&cmd_buff[1], display->data, display->data_size);

    i2c_cmd_handle_t cmd_handler = i2c_cmd_link_create();
    i2c_master_start(cmd_handler);
    i2c_master_write_byte(cmd_handler, (ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd_handler, cmd_buff, display->data_size + 1, true);
    i2c_master_stop(cmd_handler);

    esp_err_t err = i2c_master_cmd_begin(display->i2c_num, cmd_handler, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd_handler);

    return err;
}

esp_err_t init_display(struct ssd1306_t* display, i2c_port_t i2c_num, uint8_t width, uint8_t height) {

    static uint8_t init_cmds[27] = { 0xAE, // Display OFF
			0x20, 0x00, // Horizontal addressing
			0xB0, // Page 0 start
			0xC8, // COM scan direction
			0x00, // Low column
			0x10, // High column
			0x40, // Start line
			0x81, 0x7F, // Contrast
			0xA1, // Segment remap
			0xA6, // Normal display
			0xA8, 0x1F, // Multiplex 32
			0xD3, 0x00, // Display offset
			0xD5, 0x80, // Clock divide
			0xD9, 0xF1, // Pre-charge
			0xDA, 0x02, // COM pins for 32 rows
			0xDB, 0x40, // VCOM detect
			0x8D, 0x14, // Charge pump on
			0xAF // Display ON
			};

    display->i2c_num = i2c_num;

    display->width = width;
    display->height = height;

	display->cmd = init_cmds;
	display->cmd_size = sizeof(init_cmds);

	memset(display->frame_buffer, 0x00, 512);

	display->pages_modified = 0;

	return send_commands(display);
}

esp_err_t clear_display(struct ssd1306_t* display) {

    uint8_t cmds[3] = { 0xB0, 0x00, 0x10 };
    uint8_t data[128];

    memset(data, 0x00, sizeof(data));

	display->cmd = cmds;
	display->data = data;

	display->cmd_size = 3;
	display->data_size = 128;

    esp_err_t err;
    for (uint16_t page = 0; page < 4; page++) {

        display->cmd[0] = 0xB0 + page;

        err = send_commands(display);
        if (err != ESP_OK) {
            return err;
        }

        err = send_data(display);
        if (err != ESP_OK) {
            return err;
        }
    }

    return ESP_OK;

}
void clear_frame_buffer(struct ssd1306_t* display) {

    memset(display->frame_buffer, 0x00, 512);
}

esp_err_t flush(struct ssd1306_t* display) {

    uint8_t cmds[3] = { 0xB0, 0x00, 0x10 };

	display->cmd = cmds;

	display->cmd_size = 3;
	display->data_size = 128;

    esp_err_t err;
    for (uint16_t page = 0; page < 4; page++) {

        if ((display->pages_modified & (1 << page))) {

			display->cmd[0] = 0xB0 + page;
			err = send_commands(display);

			if (err != ESP_OK)
				return err;

			display->data = &display->frame_buffer[page * display->width];
			display->data_size = display->width;
			err = send_data(display);

			if (err != ESP_OK)
				return err;
		}
    }

    return ESP_OK;
}
