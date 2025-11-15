#include <M5Unified.h>
#include <esp_log.h>
#include <led_strip.h>

static const char* TAG = "M5STACK";

#define LED_GPIO 27
#define LED_COUNT 25  // 5x5 matrix

extern "C" void app_main(void)
{
    // Initialize M5Stack Atom Matrix
    auto cfg = M5.config();
    M5.begin(cfg);
    
    ESP_LOGI(TAG, "M5 Atom Matrix Initialized");
    
    // Configure LED strip
    led_strip_config_t strip_config = {};
    strip_config.strip_gpio_num = LED_GPIO;
    strip_config.max_leds = LED_COUNT;
    strip_config.led_pixel_format = LED_PIXEL_FORMAT_GRB;
    strip_config.led_model = LED_MODEL_WS2812;
    
    led_strip_rmt_config_t rmt_config = {};
    rmt_config.clk_src = RMT_CLK_SRC_DEFAULT;
    rmt_config.resolution_hz = 10 * 1000 * 1000; // 10MHz
    rmt_config.flags.with_dma = false;
    
    led_strip_handle_t led_strip = NULL;
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    
    ESP_LOGI(TAG, "LED Strip initialized");
    
    // Clear all LEDs
    led_strip_clear(led_strip);
    
    // The Atom Matrix is a 5x5 LED matrix (25 LEDs total)
    // LEDs are numbered 0-24 in this layout:
    //  0   1   2   3   4
    //  5   6   7   8   9
    // 10  11  12  13  14
    // 15  16  17  18  19
    // 20  21  22  23  24
    
    // Light up the second column (column 1) in GREEN
    led_strip_set_pixel(led_strip, 1, 0, 50, 0);   // Row 0, Col 1
    led_strip_set_pixel(led_strip, 6, 0, 50, 0);   // Row 1, Col 1
    led_strip_set_pixel(led_strip, 11, 0, 50, 0);  // Row 2, Col 1
    led_strip_set_pixel(led_strip, 16, 0, 50, 0);  // Row 3, Col 1
    led_strip_set_pixel(led_strip, 21, 0, 50, 0);  // Row 4, Col 1
    
    // Light up the fourth column (column 3) in RED
    led_strip_set_pixel(led_strip, 3, 50, 0, 0);   // Row 0, Col 3
    led_strip_set_pixel(led_strip, 8, 50, 0, 0);   // Row 1, Col 3
    led_strip_set_pixel(led_strip, 13, 50, 0, 0);  // Row 2, Col 3
    led_strip_set_pixel(led_strip, 18, 50, 0, 0);  // Row 3, Col 3
    led_strip_set_pixel(led_strip, 23, 50, 0, 0);  // Row 4, Col 3
    
    // Refresh the strip to send the data
    led_strip_refresh(led_strip);
    
    ESP_LOGI(TAG, "LED Pattern displayed - Column 1 (Green), Column 3 (Red)");
    
    // Main loop
    while (1) {
        M5.update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
