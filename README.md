# M5Stack Atom Matrix Display

Hello World application for M5Stack Atom Matrix ESP32 device.

**Product**: [M5Stack Atom Matrix](https://shop.m5stack.com/products/atom-matrix-esp32-development-kit)  
**Documentation**: [Official Docs](https://docs.m5stack.com/en/core/ATOM%20Matrix)

## Hardware Specifications

**Microcontroller**

- ESP32-PICO-D4 (dual-core 240 MHz)
- 520 KB SRAM, 4 MB Flash
- Wi-Fi & Bluetooth

**Display & Sensors**

- 5×5 RGB LED Matrix (WS2812C)
- MPU6886 IMU (3-axis gyro + accelerometer)
- IR transmitter

**Interfaces**

- USB Type-C (programming & power)
- HY2.0-4P port (I2C, GPIO, UART)
- GPIO: 19, 21, 22, 23, 25, 33

**Physical**

- Dimensions: 24 × 24 × 14 mm
- Weight: 3g
- Power: 5V @ 500mA

## Build & Flash

```bash
get_idf.py
idf.py build
idf.py -p <PORT> flash monitor
```
