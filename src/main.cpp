#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <WiFi.h>
#include <HTTPClient.h>


#include "secrets.h"


#ifndef ESP_EXT1_WAKEUP_ANY_LOW
#include <esp_sleep.h>
#define ESP_EXT1_WAKEUP_ANY_LOW (esp_sleep_ext1_wakeup_mode_t)0
#endif


#include <Arduino.h>

#include "SSD1306Wire.h"
#include <NimBLEDevice.h>

#include <BleKeyboard.h>
#include <vector>
#include "DisplayManager.h"


bool wifiEnabled = false;
bool wifiConnected = false;

void connectWiFi() {
    Serial.println("[WiFi] Connecting to SSID: " WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 5000) {
        delay(100);
        Serial.print("[WiFi] Status: ");
        Serial.println(WiFi.status());
    }
    wifiConnected = (WiFi.status() == WL_CONNECTED);
    if (wifiConnected) {
        Serial.print("[WiFi] Connected! IP address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("[WiFi] Connection failed.");
    }
}

void disconnectWiFi() {
    Serial.println("[WiFi] Disconnecting WiFi.");
    WiFi.disconnect(true);
    wifiConnected = false;
}

void toggleWiFi() {
    if (wifiEnabled) {
        Serial.println("[WiFi] Toggling WiFi OFF");
        disconnectWiFi();
        wifiEnabled = false;
    } else {
        Serial.println("[WiFi] Toggling WiFi ON");
        connectWiFi();
        wifiEnabled = true;
    }
}




#define I2C_SDA 21
#define I2C_SCL 22
#define SSD1306_ADDRESS 0x3c

// Button pin definitions
#define BUTTON_UP 32
#define BUTTON_DOWN 33
#define BUTTON_CENTER  39
#define BUTTON_LEFT  34
#define BUTTON_RIGHT  36

// Battery voltage sense pin
#define BATTERY_ADC_PIN 35

// Forward declaration
float readBatteryVoltage();

SSD1306Wire display(SSD1306_ADDRESS, I2C_SDA, I2C_SCL);
BleKeyboard bleKeyboard("T18", "LilyGo", 100);


DisplayManager displayManager;

// Button handler stubs with debug logging
unsigned long lastActivityTime = 0;
const unsigned long DEEP_SLEEP_TIMEOUT_MS = 10UL * 60UL * 1000UL; // 10 minutes

void resetSleepTimer() {
    lastActivityTime = millis();
}

void showWithBattery(const std::vector<String>& lines, uint32_t displayTimeMs) {
    float vbat = readBatteryVoltage();
    displayManager.setBatteryVoltage(vbat);
    displayManager.showLines(lines, displayTimeMs);
}

void handleButtonUp(){
     //resetSleepTimer(); Serial.println("DEBUG: Up pressed"); 
     //showWithBattery({"Up pressed"}, 1000); 
}
void handleButtonDown()  { 
    resetSleepTimer();
    Serial.println("DEBUG: Down pressed");
    toggleWiFi();
    if (wifiEnabled) {
        if (wifiConnected) {
            showWithBattery({"WiFi Connected"}, 2000);
        } else {
            showWithBattery({"WiFi Connecting..."}, 2000);
        }
    } else {
        showWithBattery({"WiFi Off"}, 2000);
    }
}

String buildUrl(const char* path) {
    String url = "http://";
    url += TGT_IP__ADDRESS;
    url += ":";
    url += TGT_PORT;
    url += "/";
    url += path;
    return url;
}

void httpGetAndDisplay(const char* path) {
    if (wifiConnected) {
        String url = buildUrl(path);
        Serial.print("[HTTP] GET: ");
        Serial.println(url);
        HTTPClient http;
        http.begin(url);
        int httpCode = http.GET();
        if (httpCode > 0) {
            // Success: do not display anything
        } else {
            Serial.print("[HTTP] Error code: ");
            Serial.println(httpCode);
            Serial.print("[HTTP] Error reason: ");
            Serial.println(http.errorToString(httpCode));
            String errorMsg = String("Error: ") + http.errorToString(httpCode);
            float vbat = readBatteryVoltage();
            int percent = displayManager.estimateBatteryPercent(vbat);
            showWithBattery({errorMsg}, 2000);
        }
        http.end();
    } else {
        showWithBattery({"WiFi Not Connected"}, 2000);
    }
}

void handleButtonLeft() {
    resetSleepTimer();
    Serial.println("DEBUG: Left pressed");
    if (bleKeyboard.isConnected()) {
        bleKeyboard.press(KEY_LEFT_ARROW);
        delay(10);
        bleKeyboard.release(KEY_LEFT_ARROW);
        showWithBattery({""}, 2000);
    } else if (wifiConnected) {
        httpGetAndDisplay(PATH_BACK);
    } else {
        showWithBattery({"Connected"}, 2000);
    }
}

void handleButtonRight()  {
    resetSleepTimer();
    Serial.println("DEBUG: Right pressed");
    if (bleKeyboard.isConnected()) {
        bleKeyboard.press(KEY_RIGHT_ARROW);
        delay(10);
        bleKeyboard.release(KEY_RIGHT_ARROW);
        showWithBattery({""}, 2000);
    } else if (wifiConnected) {
        httpGetAndDisplay(PATH_FORWARD);
    } else {
        showWithBattery({"Not Connected"}, 2000);
    }
}

void handleButtonCenter() {
    resetSleepTimer();
    String bleStatus = bleKeyboard.isConnected() ? "BLE Connected" : "BLE Not Connected";
    String wifiStatus = wifiConnected ? "WIFI Connected" : "WIFI Not Connected";
    float vbat = readBatteryVoltage();
    int percent = displayManager.estimateBatteryPercent(vbat);
    showWithBattery({bleStatus, wifiStatus}, 3000);
}

// Battery voltage reading
float readBatteryVoltage() {
    int raw = analogRead(BATTERY_ADC_PIN);
    // Adjust the following based on your voltage divider and ESP32 ADC reference
    float voltage = (raw / 4095.0) * 3.3 * 2.0; // 2.0: voltage divider ratio
    return voltage;
}



void setup() {
    Serial.begin(115200);

    // Print wakeup reason
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    Serial.print("Wakeup reason: ");
    switch (wakeup_reason) {
        case ESP_SLEEP_WAKEUP_EXT1: Serial.println("EXT1 (button press)"); break;
        case ESP_SLEEP_WAKEUP_EXT0: Serial.println("EXT0"); break;
        case ESP_SLEEP_WAKEUP_TIMER: Serial.println("TIMER"); break;
        case ESP_SLEEP_WAKEUP_TOUCHPAD: Serial.println("TOUCHPAD"); break;
        case ESP_SLEEP_WAKEUP_ULP: Serial.println("ULP"); break;
        case ESP_SLEEP_WAKEUP_GPIO: Serial.println("GPIO"); break;
        case ESP_SLEEP_WAKEUP_UART: Serial.println("UART"); break;
        case ESP_SLEEP_WAKEUP_WIFI: Serial.println("WIFI"); break;
        case ESP_SLEEP_WAKEUP_COCPU: Serial.println("COCPU"); break;
        case ESP_SLEEP_WAKEUP_COCPU_TRAP_TRIG: Serial.println("COCPU_TRAP_TRIG"); break;
        case ESP_SLEEP_WAKEUP_BT: Serial.println("BT"); break;
        case ESP_SLEEP_WAKEUP_UNDEFINED: Serial.println("UNDEFINED"); break;
        default: Serial.println((int)wakeup_reason); break;
    }





    pinMode(19, OUTPUT);         // Onboard LED
    digitalWrite(19, LOW);      // Turn LED ON (or OFF if active HIGH)
    pinMode(BUTTON_UP, INPUT_PULLUP);
    pinMode(BUTTON_DOWN, INPUT_PULLUP);
    pinMode(BUTTON_CENTER, INPUT_PULLUP);
    pinMode(BUTTON_LEFT, INPUT_PULLUP);
    pinMode(BUTTON_RIGHT, INPUT_PULLUP);
    pinMode(BATTERY_ADC_PIN, INPUT);
    displayManager.begin();
    showWithBattery({"Starting up..."}, 3000);
    // Enable bonding (pairing persistence) for NimBLE
    NimBLEDevice::setSecurityAuth(true, false, false); // bonding only, no MITM, no SC
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    //NimBLEDevice::(ESP_LE_AUTH_REQ_SC_MITM); // Use legacy pairing for compatibility 
    bleKeyboard.begin();
    resetSleepTimer();

    WiFi.mode(WIFI_OFF);
    wifiEnabled = false;
    wifiConnected = false;
}

unsigned long now = 0;

void loop() {
    now = millis();
    // Button short press detection (simple polling, debounced)
    static uint8_t lastStateUp = HIGH, lastStateDown = HIGH, lastStateCenter = HIGH, lastStateLeft = HIGH, lastStateRight = HIGH;
    uint8_t stateUp = digitalRead(BUTTON_UP);
    uint8_t stateDown = digitalRead(BUTTON_DOWN);
    uint8_t stateCenter = digitalRead(BUTTON_CENTER);
    uint8_t stateLeft = digitalRead(BUTTON_LEFT);
    uint8_t stateRight = digitalRead(BUTTON_RIGHT);

    if (lastStateUp == HIGH && stateUp == LOW) handleButtonUp();
    if (lastStateDown == HIGH && stateDown == LOW) handleButtonDown();
    if (lastStateCenter == HIGH && stateCenter == LOW) handleButtonCenter();
    if (lastStateLeft == HIGH && stateLeft == LOW) handleButtonLeft();
    if (lastStateRight == HIGH && stateRight == LOW) handleButtonRight();

    lastStateUp = stateUp;
    lastStateDown = stateDown;
    lastStateCenter = stateCenter;
    lastStateLeft = stateLeft;
    lastStateRight = stateRight;

    // Example: read battery voltage (not displayed yet)
    // float vbat = readBatteryVoltage();

    displayManager.update(millis());

    // Deep sleep check
    if (now - lastActivityTime > DEEP_SLEEP_TIMEOUT_MS) {
        Serial.println("Entering deep sleep due to inactivity");
        displayManager.showLines({"Sleeping..."}, 1000);
        delay(1000);
        // Turn off the display before sleep
        display.displayOff();


        // Only configure RTC IO and wakeup for BUTTON_CENTER (GPIO 39)
        rtc_gpio_deinit((gpio_num_t)BUTTON_CENTER);
        rtc_gpio_pullup_en((gpio_num_t)BUTTON_CENTER);
        rtc_gpio_pulldown_dis((gpio_num_t)BUTTON_CENTER);

        // Configure wakeup on BUTTON_CENTER only
        uint64_t wakeup_mask = (1ULL << BUTTON_CENTER);
        esp_sleep_enable_ext1_wakeup(wakeup_mask, ESP_EXT1_WAKEUP_ANY_LOW); // wake on BUTTON_CENTER LOW
        gpio_set_pull_mode((gpio_num_t)BUTTON_CENTER, GPIO_PULLUP_ONLY);

        esp_deep_sleep_start();
    }

    delay(10);
}
