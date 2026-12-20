#include "DisplayManager.h"
#include <string.h>

DisplayManager::DisplayManager(int width, int height, int resetPin)
    : display(width, height, &Wire, resetPin), screenWidth(width), screenHeight(height) {}

void DisplayManager::init() {
    Wire.begin(21, 22); // ESP32 SDA = 21, SCL = 22

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println(F("SSD1306 allocation failed at 0x3C. Trying 0x3D..."));
        if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
            Serial.println(F("SSD1306 allocation failed completely! Check wiring."));
            return;
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    display.setCursor(14, 18);
    display.println(F("SOLAR TRACKER v2.0"));
    display.setCursor(24, 34);
    display.println(F("Initializing..."));
    display.display();
    delay(1500);
}

void DisplayManager::setAIResults(float nextHourTempC, const char* airLabel,
                                  bool resultsAvailable, bool historyReady, uint8_t pastHoursCount) {
    aiNextHourTemperature = nextHourTempC;
    aiResultsAvailable = resultsAvailable;
    aiHistoryReady = historyReady;
    aiPastHoursCount = pastHoursCount;

    if (airLabel == nullptr) airLabel = "Unknown";
    snprintf(aiAirLabel, sizeof(aiAirLabel), "%s", airLabel);
}

void DisplayManager::updateScreen(float temp, float hum, int air, int rain, int ldrAvg,
                                  int angleH, int angleV, const char* labelStr) {
    const unsigned long now = millis();
    if (!pageStateInitialized) {
        lastPageSwitch = now;
        pageStateInitialized = true;
    }

    // Show the original display page for 5 seconds, then the compact AI page for 3 seconds.
    const unsigned long pageDuration = showAIPage ? 3000UL : 5000UL;
    if (now - lastPageSwitch >= pageDuration) {
        showAIPage = !showAIPage;
        lastPageSwitch = now;
    }

    if (showAIPage) {
        drawAIScreen();
    } else {
        drawLegacyScreen(temp, hum, air, rain, ldrAvg, angleH, angleV, labelStr);
    }
}

// Original OLED page retained with its existing fields/layout.
void DisplayManager::drawLegacyScreen(float temp, float hum, int air, int rain, int ldrAvg,
                                      int angleH, int angleV, const char* labelStr) {
    display.clearDisplay();

    // Outer Border Box
    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

    // Header Banner
    display.fillRect(1, 1, 126, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(18, 3);
    display.print(F(" SMART SOLAR SYSTEM "));

    display.setTextColor(SSD1306_WHITE);

    // Environment & Sensors Line 1
    display.setCursor(4, 14);
    display.printf("T:%.1fC H:%.0f%% R:%d", temp, hum, rain);

    // Environment & Sensors Line 2 (Air & Light Intensity)
    display.setCursor(4, 24);
    display.printf("Air:%d LDR:%d", air, ldrAvg);

    // Dynamic Weather State / Mode
    display.setCursor(4, 35);
    display.printf("Mode: %s", labelStr);

    // Divider Line
    display.drawFastHLine(4, 46, 120, SSD1306_WHITE);

    // Tracker Angles Section
    display.setCursor(4, 51);
    display.printf("H:%3dDeg V:%3dDeg", angleH, angleV);

    // Existing live activity blink dot
    if (millis() - lastAnimToggle > 500) {
        animState = !animState;
        lastAnimToggle = millis();
    }
    if (animState) {
        display.fillCircle(120, 56, 2, SSD1306_WHITE);
    }

    display.display();
}

// New compact AI page so the existing sensor/tracker page remains unchanged.
void DisplayManager::drawAIScreen() {
    display.clearDisplay();
    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    display.fillRect(1, 1, 126, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(34, 3);
    display.print(F("AI FORECAST"));
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(5, 19);
    if (aiResultsAvailable) {
        display.printf("Temp +1h: %.1f C", aiNextHourTemperature);
    } else {
        display.print(F("Temp +1h: waiting..."));
    }

    display.setCursor(5, 31);
    display.printf("Air AI: %s", aiAirLabel);

    display.setCursor(5, 43);
    if (aiHistoryReady) {
        display.print(F("History: ready"));
    } else {
        display.printf("History: %u/5 prior h", (unsigned int)aiPastHoursCount);
    }

    display.drawFastHLine(4, 55, 120, SSD1306_WHITE);
    display.setCursor(5, 56);
    display.print(F("AI results -> Blynk"));
    display.display();
}
