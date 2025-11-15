# Available source files:
# 1. matrix-display.cpp          (led_strip library, simple)
# 2. matrix-display-rmt.cpp      (direct RMT driver, Blue & Yellow)
# 3. matrix-display-m5unified.cpp (M5Unified + led_strip, Cyan & Magenta, button support) ✅
# 4. matrix-display-m5atom.cpp   (Arduino-only, won't work in ESP-IDF)

idf_component_register(SRCS "matrix-display-m5unified.cpp"
                    INCLUDE_DIRS ".")

# Other versions:
# idf_component_register(SRCS "matrix-display.cpp" INCLUDE_DIRS ".")
# idf_component_register(SRCS "matrix-display-rmt.cpp" INCLUDE_DIRS ".")
