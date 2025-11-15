#include <M5Unified.h>
#include <esp_log.h>
#include <driver/rmt_tx.h>
#include <string.h>

static const char* TAG = "RMT";

#define LED_GPIO 27
#define LED_COUNT 25  // 5x5 matrix

// WS2812 timing parameters (in nanoseconds)
#define WS2812_T0H_NS 350
#define WS2812_T0L_NS 900
#define WS2812_T1H_NS 900
#define WS2812_T1L_NS 350
#define WS2812_RESET_US 280

static rmt_channel_handle_t led_chan = NULL;
static rmt_encoder_handle_t led_encoder = NULL;

// RGB pixel structure
typedef struct {
    uint8_t g;  // WS2812 uses GRB order
    uint8_t r;
    uint8_t b;
} rgb_t;

static rgb_t led_buffer[LED_COUNT];

// Simple byte encoder for RMT
typedef struct {
    rmt_encoder_t base;
    rmt_encoder_t *bytes_encoder;
    rmt_encoder_t *copy_encoder;
    int state;
    rmt_symbol_word_t reset_code;
} rmt_led_strip_encoder_t;

static size_t rmt_encode_led_strip(rmt_encoder_t *encoder, rmt_channel_handle_t channel,
                                    const void *primary_data, size_t data_size,
                                    rmt_encode_state_t *ret_state)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_encoder_handle_t bytes_encoder = led_encoder->bytes_encoder;
    rmt_encoder_handle_t copy_encoder = led_encoder->copy_encoder;
    rmt_encode_state_t session_state = RMT_ENCODING_RESET;
    rmt_encode_state_t state = RMT_ENCODING_RESET;
    size_t encoded_symbols = 0;
    
    switch (led_encoder->state) {
    case 0: // send RGB data
        encoded_symbols += bytes_encoder->encode(bytes_encoder, channel, primary_data, data_size, &session_state);
        if (session_state & RMT_ENCODING_COMPLETE) {
            led_encoder->state = 1; // switch to next state when current encoding session finished
        }
        if (session_state & RMT_ENCODING_MEM_FULL) {
            state = (rmt_encode_state_t)(state | RMT_ENCODING_MEM_FULL);
            goto out; // yield if there's no free space to put other encoding artifacts
        }
    // fall-through
    case 1: // send reset code
        encoded_symbols += copy_encoder->encode(copy_encoder, channel, &led_encoder->reset_code,
                                                 sizeof(rmt_symbol_word_t), &session_state);
        if (session_state & RMT_ENCODING_COMPLETE) {
            led_encoder->state = RMT_ENCODING_RESET; // back to the initial encoding session
            state = (rmt_encode_state_t)(state | RMT_ENCODING_COMPLETE);
        }
        if (session_state & RMT_ENCODING_MEM_FULL) {
            state = (rmt_encode_state_t)(state | RMT_ENCODING_MEM_FULL);
            goto out; // yield if there's no free space to put other encoding artifacts
        }
    }
out:
    *ret_state = state;
    return encoded_symbols;
}

static esp_err_t rmt_del_led_strip_encoder(rmt_encoder_t *encoder)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_del_encoder(led_encoder->bytes_encoder);
    rmt_del_encoder(led_encoder->copy_encoder);
    free(led_encoder);
    return ESP_OK;
}

static esp_err_t rmt_led_strip_encoder_reset(rmt_encoder_t *encoder)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_encoder_reset(led_encoder->bytes_encoder);
    rmt_encoder_reset(led_encoder->copy_encoder);
    led_encoder->state = RMT_ENCODING_RESET;
    return ESP_OK;
}

static esp_err_t rmt_new_led_strip_encoder(rmt_encoder_handle_t *ret_encoder)
{
    esp_err_t ret = ESP_OK;
    rmt_led_strip_encoder_t *led_encoder = (rmt_led_strip_encoder_t *)calloc(1, sizeof(rmt_led_strip_encoder_t));
    if (!led_encoder) {
        return ESP_ERR_NO_MEM;
    }
    led_encoder->base.encode = rmt_encode_led_strip;
    led_encoder->base.del = rmt_del_led_strip_encoder;
    led_encoder->base.reset = rmt_led_strip_encoder_reset;
    
    // WS2812 timing at 40MHz (25ns per tick)
    // T0H: 350ns = 14 ticks, T0L: 900ns = 36 ticks
    // T1H: 900ns = 36 ticks, T1L: 350ns = 14 ticks
    rmt_bytes_encoder_config_t bytes_encoder_config = {};
    bytes_encoder_config.bit0.level0 = 1;
    bytes_encoder_config.bit0.duration0 = 14; // T0H = 350ns (14 × 25ns)
    bytes_encoder_config.bit0.level1 = 0;
    bytes_encoder_config.bit0.duration1 = 36; // T0L = 900ns (36 × 25ns)
    bytes_encoder_config.bit1.level0 = 1;
    bytes_encoder_config.bit1.duration0 = 36; // T1H = 900ns (36 × 25ns)
    bytes_encoder_config.bit1.level1 = 0;
    bytes_encoder_config.bit1.duration1 = 14; // T1L = 350ns (14 × 25ns)
    bytes_encoder_config.flags.msb_first = 1;
    
    ret = rmt_new_bytes_encoder(&bytes_encoder_config, &led_encoder->bytes_encoder);
    if (ret != ESP_OK) {
        if (led_encoder->bytes_encoder) {
            rmt_del_encoder(led_encoder->bytes_encoder);
        }
        free(led_encoder);
        return ret;
    }
    
    rmt_copy_encoder_config_t copy_encoder_config = {};
    ret = rmt_new_copy_encoder(&copy_encoder_config, &led_encoder->copy_encoder);
    if (ret != ESP_OK) {
        if (led_encoder->bytes_encoder) {
            rmt_del_encoder(led_encoder->bytes_encoder);
        }
        if (led_encoder->copy_encoder) {
            rmt_del_encoder(led_encoder->copy_encoder);
        }
        free(led_encoder);
        return ret;
    }
    
    // Reset code: 280us low at 40MHz
    // 280µs = 280,000ns / 25ns = 11,200 ticks
    // Split into two symbols (max ~32K per symbol)
    led_encoder->reset_code.duration0 = 5600; // 140µs
    led_encoder->reset_code.level0 = 0;
    led_encoder->reset_code.duration1 = 5600; // 140µs
    led_encoder->reset_code.level1 = 0;
    
    *ret_encoder = &led_encoder->base;
    return ESP_OK;
}

static void led_strip_set_pixel(int index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= 0 && index < LED_COUNT) {
        led_buffer[index].r = r;
        led_buffer[index].g = g;
        led_buffer[index].b = b;
    }
}

static void led_strip_clear(void)
{
    memset(led_buffer, 0, sizeof(led_buffer));
}

static void led_strip_refresh(void)
{
    rmt_transmit_config_t tx_config = {};
    tx_config.loop_count = 0;
    rmt_transmit(led_chan, led_encoder, led_buffer, sizeof(led_buffer), &tx_config);
    rmt_tx_wait_all_done(led_chan, portMAX_DELAY);
}

extern "C" void app_main(void)
{
    // Initialize M5Stack Atom Matrix
    auto cfg = M5.config();
    M5.begin(cfg);
    
    ESP_LOGI(TAG, "M5 Atom Matrix Initialized (Direct RMT)");
    
    // Configure RMT TX channel
    rmt_tx_channel_config_t tx_chan_config = {};
    tx_chan_config.clk_src = RMT_CLK_SRC_DEFAULT;
    tx_chan_config.gpio_num = (gpio_num_t)LED_GPIO;
    tx_chan_config.mem_block_symbols = 64;
    tx_chan_config.resolution_hz = 40 * 1000 * 1000; // 40MHz = 25ns per tick (better resolution)
    tx_chan_config.trans_queue_depth = 4;
    
    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, &led_chan));
    ESP_ERROR_CHECK(rmt_new_led_strip_encoder(&led_encoder));
    ESP_ERROR_CHECK(rmt_enable(led_chan));
    
    ESP_LOGI(TAG, "RMT channel configured");
    
    // Clear all LEDs
    led_strip_clear();
    led_strip_refresh();
    
    // Light up the second column (column 1) in BLUE
    led_strip_set_pixel(1, 0, 0, 50);   // Row 0, Col 1
    led_strip_set_pixel(6, 0, 0, 50);   // Row 1, Col 1
    led_strip_set_pixel(11, 0, 0, 50);  // Row 2, Col 1
    led_strip_set_pixel(16, 0, 0, 50);  // Row 3, Col 1
    led_strip_set_pixel(21, 0, 0, 50);  // Row 4, Col 1
    
    // Light up the fourth column (column 3) in YELLOW (Red + Green)
    led_strip_set_pixel(3, 50, 50, 0);   // Row 0, Col 3
    led_strip_set_pixel(8, 50, 50, 0);   // Row 1, Col 3
    led_strip_set_pixel(13, 50, 50, 0);  // Row 2, Col 3
    led_strip_set_pixel(18, 50, 50, 0);  // Row 3, Col 3
    led_strip_set_pixel(23, 50, 50, 0);  // Row 4, Col 3
    
    led_strip_refresh();
    
    ESP_LOGI(TAG, "LED Pattern displayed using direct RMT - Column 1 (Blue), Column 3 (Yellow)");
    
    // Main loop
    while (1) {
        M5.update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

