#include "DisplayManager.h"
#include "SSD1306Wire.h"

extern SSD1306Wire display;

void DisplayManager::begin() {
    display.init();
    display.clear();
    display.setFont(ArialMT_Plain_10);
    display.display();
    isBlanked = false;
}

void DisplayManager::showLines(const std::vector<String>& lines, uint32_t displayTimeMs) {
    display.clear();
    std::vector<String> linesWithBattery = lines;
    // Add battery info as last line
    int percent = estimateBatteryPercent(lastBatteryVoltage);
    char buf[24];
    snprintf(buf, sizeof(buf), "Battery: %d%%", percent);
    linesWithBattery.push_back(String(buf));
    const int lineHeight = 11; // Font height for ArialMT_Plain_10
    int totalHeight = linesWithBattery.size() * lineHeight;
    int yStart = (display.getHeight() - totalHeight) / 2;
    int y = yStart;
    for (const auto& line : linesWithBattery) {
        int16_t x = (display.getWidth() - display.getStringWidth(line)) / 2;
        display.drawString(x, y, line);
        y += lineHeight;
    }
    display.display();
    lastUpdate = millis();
    displayDuration = displayTimeMs;
    Serial.println("now:" + String(lastUpdate) + ", duration: " + String(displayDuration));
    isBlanked = false;
}

void DisplayManager::setBatteryVoltage(float voltage) {
    lastBatteryVoltage = voltage;
}

// Estimate battery percent for 18650 cell (approx. 4.2V full, 3.0V empty)
int DisplayManager::estimateBatteryPercent(float voltage) {
    if (voltage >= 4.2) return 100;
    if (voltage <= 3.0) return 0;
    // Linear approximation
    return (int)(((voltage - 3.0) / (4.2 - 3.0)) * 100.0 + 0.5);
}

void DisplayManager::update(unsigned long now) {
    if (!isBlanked && displayDuration > 0 && (now - lastUpdate > displayDuration)) {
        Serial.println("Blanking display");
        Serial.println("now:" + String(now) + ", lastUpdate: " + String(lastUpdate) + ", duration: " + String(displayDuration));
        blank();
    }
}

void DisplayManager::blank() {
    display.clear();
    display.display();
    // TODO: turn off backlight if supported
    isBlanked = true;
}
