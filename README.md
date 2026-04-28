
# Arduino Project for Lilygo T18 v2.2

This project targets the Lilygo T18 v2.2 (ESP32-based) board using the Arduino IDE or Arduino extension for VS Code.

## Features
- Example: Blink onboard LED
- BLE Keyboard Example
- OLED Display Example

## Getting Started
1. Open this folder in VS Code with the Arduino extension installed.
2. Open `src/main.cpp` or `src/ble_keyboard_example.cpp`.
3. Select the correct board: **ESP32 Dev Module** (or Lilygo T18 if available).
4. Select the correct port.
5. Click the **Upload** button or use the Arduino commands to upload the code.

## Board Info
- Board: Lilygo T18 v2.2 (ESP32, use **ESP32 Dev Module** as a close match)
- Framework: Arduino

## File Structure
- `src/main.cpp`: OLED display example
- `src/ble_keyboard_example.cpp`: BLE keyboard example

---

You can delete `platformio.ini` as it is not needed for Arduino projects.