#include <stdint.h>
#include "esp_err.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"


#define PIN_MOSI 40
#define PIN_SCLK 41
#define PIN_CS 42
#define PIN_DC 14
#define PIN_RST 2

/* 
    1- Create a bus
    2- Allocate an LCD IO device handle from the SPI bus
    3- Install the LCD controller driver
*/


// bus config
static spi_bus_config_t buscfg = {
    .mosi_io_num = PIN_MOSI,
    .miso_io_num = -1,
    .sclk_io_num = PIN_SCLK,
    .max_transfer_sz = 320 * 240 * 2,
};


// io device config
static esp_lcd_panel_io_handle_t io_handle;

static esp_lcd_panel_io_spi_config_t io_cfg = {
    .dc_gpio_num = PIN_DC,
    .cs_gpio_num = PIN_CS,
    .pclk_hz = 80 * 1000 * 1000,
    .lcd_cmd_bits = 8,
    .lcd_param_bits = 8,
    .spi_mode = 0,
    .trans_queue_depth = 10,
};

static esp_lcd_panel_dev_config_t panel_cfg = {
    .reset_gpio_num = PIN_RST,
    .color_space = ESP_LCD_COLOR_SPACE_RGB,
    .bits_per_pixel = 16,
};


esp_err_t panel_init(esp_lcd_panel_handle_t* panel) {
    ESP_ERROR_CHECK(spi_bus_initialize(
        SPI2_HOST, 
        &buscfg, 
        SPI_DMA_CH_AUTO
    ));

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(
        (esp_lcd_spi_bus_handle_t)SPI2_HOST,
        &io_cfg,
        &io_handle
    ));

    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(
        io_handle, 
        &panel_cfg, 
        panel
    ));

    esp_lcd_panel_reset(*panel);
    esp_lcd_panel_init(*panel);
    esp_lcd_panel_disp_on_off(*panel, true);
    esp_lcd_panel_invert_color(*panel, true);
    esp_lcd_panel_swap_xy(*panel, true);
    esp_lcd_panel_mirror(*panel, false, true);

    return ESP_OK;
}

esp_err_t send_frame_spi(esp_lcd_panel_handle_t panel, int w, int h, const uint8_t *data_buffer) 
{
    return esp_lcd_panel_draw_bitmap(
        panel,
        0, 0,
        w,
        h,
        data_buffer
    );
}