#include <M5Atom.h>
#include <esp_log.h>

static const char* TAG = "M5ATOM";

extern "C" void app_main(void)
{
    // Initialize M5Atom (not M5Unified)
    // Parameters: SerialEnable, I2CEnable, DisplayEnable
    M5.begin(true, false, true);
    
    ESP_LOGI(TAG, "M5 Atom initialized with M5.dis API");
    
    // Clear all LEDs
    M5.dis.clear();
    
    // Set brightness (0-255)
    M5.dis.setBrightness(50);
    
    // The Atom Matrix is a 5x5 LED matrix (25 LEDs total)
    // LEDs are numbered 0-24 in this layout:
    //  0   1   2   3   4
    //  5   6   7   8   9
    // 10  11  12  13  14
    // 15  16  17  18  19
    // 20  21  22  23  24
    
    // Light up the second column (column 1) in GREEN (0x00FF00)
    M5.dis.drawpix(1, 0x00FF00);   // Row 0, Col 1
    M5.dis.drawpix(6, 0x00FF00);   // Row 1, Col 1
    M5.dis.drawpix(11, 0x00FF00);  // Row 2, Col 1
    M5.dis.drawpix(16, 0x00FF00);  // Row 3, Col 1
    M5.dis.drawpix(21, 0x00FF00);  // Row 4, Col 1
    
    // Light up the fourth column (column 3) in RED (0xFF0000)
    M5.dis.drawpix(3, 0xFF0000);   // Row 0, Col 3
    M5.dis.drawpix(8, 0xFF0000);   // Row 1, Col 3
    M5.dis.drawpix(13, 0xFF0000);  // Row 2, Col 3
    M5.dis.drawpix(18, 0xFF0000);  // Row 3, Col 3
    M5.dis.drawpix(23, 0xFF0000);  // Row 4, Col 3
    
    ESP_LOGI(TAG, "LED Pattern displayed - Column 1 (Green), Column 3 (Red)");
    
    // Main loop
    while (1) {
        M5.update();  // Update button state
        
        // Clear display when button is pressed
        if (M5.Btn.wasPressed()) {
            ESP_LOGI(TAG, "Button pressed - clearing display");
            M5.dis.clear();
            vTaskDelay(pdMS_TO_TICKS(500));
            
            // Redraw the pattern
            M5.dis.drawpix(1, 0x00FF00);
            M5.dis.drawpix(6, 0x00FF00);
            M5.dis.drawpix(11, 0x00FF00);
            M5.dis.drawpix(16, 0x00FF00);
            M5.dis.drawpix(21, 0x00FF00);
            M5.dis.drawpix(3, 0xFF0000);
            M5.dis.drawpix(8, 0xFF0000);
            M5.dis.drawpix(13, 0xFF0000);
            M5.dis.drawpix(18, 0xFF0000);
            M5.dis.drawpix(23, 0xFF0000);
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

