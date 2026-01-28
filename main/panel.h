#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

esp_err_t panel_init(esp_lcd_panel_handle_t* panel);

esp_err_t send_frame_spi(esp_lcd_panel_handle_t panel, int w, int h, const uint8_t *data_buffer);