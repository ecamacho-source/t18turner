#pragma once
#include <Arduino.h>
#include <vector>

class DisplayManager {
public:
    void begin();
    void showLines(const std::vector<String>& lines, uint32_t displayTimeMs);
    void update(unsigned long now);
    void blank();
    void setBatteryVoltage(float voltage); // Set latest battery voltage

private:
    float lastBatteryVoltage = 0.0;
    int estimateBatteryPercent(float voltage);
private:
    uint32_t lastUpdate = 0;
    uint32_t displayDuration = 0;
    bool isBlanked = false;
};
