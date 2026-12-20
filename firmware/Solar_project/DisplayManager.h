#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class DisplayManager {
private:
    Adafruit_SSD1306 display;
    int screenWidth;
    int screenHeight;
    unsigned long lastAnimToggle = 0;
    bool animState = false;

    // Additive AI display state. The existing screen layout is retained.
    unsigned long lastPageSwitch = 0;
    bool showAIPage = false;
    bool pageStateInitialized = false;
    bool aiResultsAvailable = false;
    bool aiHistoryReady = false;
    uint8_t aiPastHoursCount = 0;
    float aiNextHourTemperature = 0.0f;
    char aiAirLabel[16] = "Unknown";

    void drawLegacyScreen(float temp, float hum, int air, int rain, int ldrAvg,
                          int angleH, int angleV, const char* labelStr);
    void drawAIScreen();

public:
    DisplayManager(int width = 128, int height = 64, int resetPin = -1);
    void init();
    void updateScreen(float temp, float hum, int air, int rain, int ldrAvg,
                      int angleH, int angleV, const char* labelStr);

    // New additive method called by the AI code; does not affect sensor/tracker logic.
    void setAIResults(float nextHourTempC, const char* airLabel,
                      bool resultsAvailable, bool historyReady, uint8_t pastHoursCount);
};

#endif
