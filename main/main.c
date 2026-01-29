/* 
    -Os to save space
*/

// TIMER DEBUG
//#define TICK(var) int64_t var = esp_timer_get_time()
//#define TOCK(var, label) printf("TIME: %lld us %s \n", esp_timer_get_time() - var, label)


#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_camera.h"
//#include "img_converters.h"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "tflite_bridge.h"
#include "panel.h"
#include "draw.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_timer.h"

#define USB_CHUNK       1024
#define CNN_W           64
#define CNN_H           64
#define ROI_W           160
#define ROI_H           160

#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1

#define CNN_FRAME_INT   10

// SCCB
#define CAM_PIN_SIOD    4
#define CAM_PIN_SIOC    5

// Sinais de sincronismo
#define CAM_PIN_VSYNC   6
#define CAM_PIN_HREF    7
#define CAM_PIN_PCLK    13
#define CAM_PIN_XCLK    15

// GPIO
#define CAM_PIN_D0      11
#define CAM_PIN_D1      9
#define CAM_PIN_D2      8
#define CAM_PIN_D3      10
#define CAM_PIN_D4      12
#define CAM_PIN_D5      18
#define CAM_PIN_D6      17
#define CAM_PIN_D7      16

//Identifiers               0b1010xxxx -> xxxx identifies who the CNN is seeing
#define NOONE_ID            0b00000000
#define IDENTIFIER_BASE     0b10100000  // Index in CNN output array
#define FELIPE_ID           0b00000001  // 0
#define MARCO_ID            0b00000010  // 1
#define CAIO_ID             0b00000011  // 2
#define DAVI_ID             0b00000100  // 3
#define LEO_ID              0b00000101  // 4
#define UNRECOGNIZED_ID     0b00000110  // 5


static const char *TAG = "CAM";
static uint8_t cnn_visualization_buf[CNN_W * CNN_H * 3]; // Frame after pre-processment for validation and visualization
static uint8_t frame_count = 0;
esp_lcd_panel_handle_t panel;

usb_serial_jtag_driver_config_t usb_cfg = {
	.rx_buffer_size = 1024,
	.tx_buffer_size = 1024,
};

static camera_config_t camera_config = {
    .pin_pwdn  = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    .xclk_freq_hz = 24000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_RGB565, 
    .frame_size = FRAMESIZE_QVGA,

    .fb_count = 2,
    .grab_mode = CAMERA_GRAB_LATEST,
    .fb_location = CAMERA_FB_IN_PSRAM
};

static int64_t t0_us = 0;
static uint32_t frames = 0;
int prev_fps = 0;

int fps_tick(void)
{
    int64_t now = esp_timer_get_time();

    if (t0_us == 0) {
        t0_us = now;
        return 0;
    }

    frames++;

    if (now - t0_us >= 1000000) { // 1 second
        float fps = frames * 1e6f / (now - t0_us);
        frames = 0;
        t0_us = now;
        prev_fps = fps;
        return fps;
    }

    return prev_fps;
}

esp_err_t camera_init(){
    if(CAM_PIN_PWDN != -1){
        gpio_set_direction((gpio_num_t)CAM_PIN_PWDN, GPIO_MODE_OUTPUT);
		gpio_set_level((gpio_num_t)CAM_PIN_PWDN, 0);
    }

    //initialize the camera
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera Init Failed");
        return err;
    }

    return ESP_OK;
}

static esp_err_t send_frame(const uint8_t *data_buffer, int w, int h, uint8_t identifier)
{
    uint32_t len = w * h * 2;
    
    uint8_t len_bytes[4];
    len_bytes[0] = (uint8_t)(len & 0xFF);
    len_bytes[1] = (uint8_t)((len >> 8) & 0xFF);
    len_bytes[2] = (uint8_t)((len >> 16) & 0xFF);
    len_bytes[3] = (uint8_t)((len >> 24) & 0xFF);
    
    // USB
    // 1. Send ID (1 Byte)
    usb_serial_jtag_write_bytes((const char*)&identifier, 1, portMAX_DELAY);
    
    // 2. Send syze (4 Bytes)
    usb_serial_jtag_write_bytes((const char*)len_bytes, 4, portMAX_DELAY);
    
    // 3. Send chunks of the frame buffer
    uint32_t sent = 0;
    while (sent < len) {
        uint32_t chunk = len - sent;
        if (chunk > USB_CHUNK) chunk = USB_CHUNK;
        
        usb_serial_jtag_write_bytes((const char*)(data_buffer + sent), chunk, portMAX_DELAY);
        sent += chunk;
    }

    return ESP_OK;
}

uint8_t process_image(size_t width, size_t height, pixformat_t format, uint8_t *buffer, size_t len)
{
	static int8_t class_index = -1; 
    uint8_t id = 0;
	frame_count++;
	
    if (format != PIXFORMAT_RGB565) {
        ESP_LOGE(TAG, "Expected RGB565, but %d", (int)format);
        return 0;
    }
    if (width < ROI_W || height < ROI_H) {
        ESP_LOGE(TAG, "Frame too small for ROI");
        return 0;
    }
	
	if (frame_count > CNN_FRAME_INT) {
		frame_count = 0;
		
		int x0 = ((int)width  - ROI_W) / 2;
	    int y0 = ((int)height - ROI_H) / 2;
		uint8_t* cnn_input = get_input_buffer();
		
	    int cnn_idx = 0;
        int vis_idx = 0;
	    for (int y = 0; y < CNN_H; y++) {
	        int ys = y0 + (y * ROI_H) / CNN_H;
	        for (int x = 0; x < CNN_W; x++) {
	            int xs = x0 + (x * ROI_W) / CNN_W;
	            
                // Pixel index on camera bufffer
                int pixel_idx = (ys * width + xs) * 2;
                 
                uint8_t hb = buffer[pixel_idx];
                uint8_t lb = buffer[pixel_idx + 1];
                uint16_t pixel = (hb << 8) | lb;

                // Extraction of RGB channels
                // RRRRRGGGGGGBBBBB
                uint8_t r = (pixel >> 11) & 0x1F;
                uint8_t g = (pixel >> 5) & 0x3F;
                uint8_t b = pixel & 0x1F;

                // Conversion to 8 bits
                r = (r << 3) | (r >> 2);
                g = (g << 2) | (g >> 4);
                b = (b << 3) | (b >> 2);

	            cnn_input[cnn_idx++] = (uint8_t)r; 
                cnn_input[cnn_idx++] = (uint8_t)g;
                cnn_input[cnn_idx++] = (uint8_t)b;
                
                cnn_visualization_buf[vis_idx++] = r;
                cnn_visualization_buf[vis_idx++] = g;
                cnn_visualization_buf[vis_idx++] = b; 	
	        }
	    }
		if (CNN_invoke()) {
			class_index = get_best_class_index();
			CNN_print_debug_scores();
		}
	}
	if (class_index == -1) id = NOONE_ID;
	else {
        // Classification by class_index - that is why it starts on case 0 (index 0)
		switch (class_index) {
            case 0: id = FELIPE_ID; break;
            case 1: id = MARCO_ID;  break;
            case 2: id = CAIO_ID;   break;
            case 3: id = DAVI_ID;   break;
            case 4: id = LEO_ID;    break;
            case 5: id = UNRECOGNIZED_ID;    break;
            default: id = NOONE_ID; break;
        }
	}

	id = IDENTIFIER_BASE + id;
    
    ESP_LOGD(TAG, "Frame is ready for the CNN");
    return id;
}

esp_err_t camera_capture(){
    //TICK(t_cam);
    camera_fb_t *fb = esp_camera_fb_get();      // FPS bottleneck: almost 70ms 
    //TOCK(t_cam, "camera_fb_get");
    if (!fb) {
        ESP_LOGE(TAG, "Camera Capture Failed");
        return ESP_FAIL;
    }

    uint8_t id = process_image(fb->width, fb->height, fb->format, fb->buf, fb->len);

    char id_name[16];
    // Classification by ID - that is why it starts on case 1 (ID 0b00000001)
    switch (id - IDENTIFIER_BASE) {                     
            case 1: strcpy(id_name, "Felipe"); break;   
            case 2: strcpy(id_name, "Marco");  break;   
            case 3: strcpy(id_name, "Caio");   break;
            case 4: strcpy(id_name, "Davi");   break;
            case 5: strcpy(id_name, "Leo");    break;
            case 6: strcpy(id_name, "Unrecognized");    break;
            default: id = NOONE_ID; strcpy(id_name, "ERROR?!?");
        }
    
    draw_string(fb->buf, fb->width, fb->height, 0, 0, id_name, COLOR_GREEN, COLOR_BLACK, 2);

    int fps = fps_tick();
    char fps_str[3];
    snprintf(fps_str, sizeof(fps_str), "%d", fps);
    draw_string(fb->buf, fb->width, fb->height, 270, 0, fps_str, COLOR_GREEN, COLOR_BLACK, 2);

    send_frame_spi(panel, fb->width, fb->height, fb->buf);

    // Streaming
    //send_frame(fb->buf, fb->width, fb->height, id);
    //send_frame(cnn_visualization_buf, CNN_W, CNN_H, id);

    esp_camera_fb_return(fb);
    return ESP_OK;
}


void app_main(void)
{
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb_cfg));
    
	if (camera_init() != ESP_OK) {
        ESP_LOGE("MAIN", "Camera failed to init! check PSRAM settings.");
        return; // Stop here!
    }
	sensor_t *s = esp_camera_sensor_get();
	s->set_vflip(s, 1);
	s->set_hmirror(s, 1);
	
	printf("Camera initialization concluded with success!\n");
    printf("Initializing screen...\n");

    ESP_ERROR_CHECK(panel_init(&panel));

	printf("Initializating CNN...\n");
	
	if(CNN_init()) {
		printf("CNN initialization concluded with success!\n");
	}
	else {
		printf("CNN initialization failed\n");
	}
	printf("Starting image capture...\n");
	
    while (true) {
        camera_capture();
        vTaskDelay(pdMS_TO_TICKS(25)); // Talvez aumentar pra 50
		/*
		static int cnt = 0;
		if (++cnt % 100 == 0) {
			ESP_LOGI("MEM", "Free heap: %lu bytes", esp_get_free_heap_size());
			ESP_LOGI("MEM", "Min free heap ever: %lu bytes", esp_get_minimum_free_heap_size());
			ESP_LOGI("MEM", "Free DRAM: %lu bytes", heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
			ESP_LOGI("MEM", "Free PSRAM: %lu bytes\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
		}
		*/
    }
}
