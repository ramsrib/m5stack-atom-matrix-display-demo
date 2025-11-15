#include <M5Unified.h>
#include <esp_log.h>
#include <led_strip.h>

static const char* TAG = "M5UNIFIED";

#define LED_COUNT 25  // 5x5 matrix

extern "C" void app_main(void)
{
    // Initialize M5Unified - it will auto-detect the board
    auto cfg = M5.config();
    M5.begin(cfg);
    
    // Get the detected board type
    auto board = M5.getBoard();
    const char* board_name = "Unknown";
    int led_gpio = -1;
    
    // Determine board and LED GPIO
    switch (board) {
        case m5::board_t::board_M5AtomMatrix:
            board_name = "ATOM Matrix";
            led_gpio = 27;
            break;
        case m5::board_t::board_M5AtomLite:
            board_name = "ATOM Lite";
            led_gpio = 27;
            break;
        case m5::board_t::board_M5AtomEcho:
            board_name = "ATOM Echo";
            led_gpio = 27;
            break;
        case m5::board_t::board_M5AtomPsram:
            board_name = "ATOM PSRAM";
            led_gpio = 27;
            break;
        case m5::board_t::board_M5AtomU:
            board_name = "ATOM U";
            led_gpio = 27;
            break;
        default:
            board_name = "Non-Atom Board";
            break;
    }
    
    ESP_LOGI(TAG, "M5Unified detected board: %s", board_name);
    
    if (led_gpio < 0) {
        ESP_LOGE(TAG, "This board doesn't have WS2812 LEDs!");
        while (1) {
            M5.update();
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        return;
    }
    
    ESP_LOGI(TAG, "Initializing LED strip on GPIO %d", led_gpio);
    
    // Configure LED strip using M5Unified-detected GPIO
    led_strip_config_t strip_config = {};
    strip_config.strip_gpio_num = led_gpio;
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
    
    // Light up the second column (column 1) in CYAN (Blue + Green)
    led_strip_set_pixel(led_strip, 1, 0, 50, 50);   // Row 0, Col 1
    led_strip_set_pixel(led_strip, 6, 0, 50, 50);   // Row 1, Col 1
    led_strip_set_pixel(led_strip, 11, 0, 50, 50);  // Row 2, Col 1
    led_strip_set_pixel(led_strip, 16, 0, 50, 50);  // Row 3, Col 1
    led_strip_set_pixel(led_strip, 21, 0, 50, 50);  // Row 4, Col 1
    
    // Light up the fourth column (column 3) in MAGENTA (Red + Blue)
    led_strip_set_pixel(led_strip, 3, 50, 0, 50);   // Row 0, Col 3
    led_strip_set_pixel(led_strip, 8, 50, 0, 50);   // Row 1, Col 3
    led_strip_set_pixel(led_strip, 13, 50, 0, 50);  // Row 2, Col 3
    led_strip_set_pixel(led_strip, 18, 50, 0, 50);  // Row 3, Col 3
    led_strip_set_pixel(led_strip, 23, 50, 0, 50);  // Row 4, Col 3
    
    // Refresh the strip to send the data
    led_strip_refresh(led_strip);
    
    ESP_LOGI(TAG, "LED Pattern displayed - Column 1 (Cyan), Column 3 (Magenta)");
    
    // Main loop with button support
    while (1) {
        M5.update();
        
        // If button A is pressed, cycle through colors
        if (M5.BtnA.wasPressed()) {
            static uint8_t color_mode = 0;
            led_strip_clear(led_strip);
            
            switch (color_mode) {
                case 0: // Cyan & Magenta (default)
                    ESP_LOGI(TAG, "Mode: Cyan & Magenta");
                    for (int i = 0; i < 5; i++) {
                        led_strip_set_pixel(led_strip, 1 + i*5, 0, 50, 50);
                        led_strip_set_pixel(led_strip, 3 + i*5, 50, 0, 50);
                    }
                    break;
                    
                case 1: // Red & Green
                    ESP_LOGI(TAG, "Mode: Red & Green");
                    for (int i = 0; i < 5; i++) {
                        led_strip_set_pixel(led_strip, 1 + i*5, 50, 0, 0);
                        led_strip_set_pixel(led_strip, 3 + i*5, 0, 50, 0);
                    }
                    break;
                    
                case 2: // Blue & Yellow
                    ESP_LOGI(TAG, "Mode: Blue & Yellow");
                    for (int i = 0; i < 5; i++) {
                        led_strip_set_pixel(led_strip, 1 + i*5, 0, 0, 50);
                        led_strip_set_pixel(led_strip, 3 + i*5, 50, 50, 0);
                    }
                    break;
                    
                case 3: // Rainbow on both columns
                    ESP_LOGI(TAG, "Mode: Rainbow");
                    for (int i = 0; i < 5; i++) {
                        uint8_t hue = i * 50;
                        led_strip_set_pixel(led_strip, 1 + i*5, hue, 50-hue, 25);
                        led_strip_set_pixel(led_strip, 3 + i*5, 50-hue, 25, hue);
                    }
                    break;
            }
            
            led_strip_refresh(led_strip);
            color_mode = (color_mode + 1) % 4;
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

