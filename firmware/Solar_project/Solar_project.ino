// --- 1. Blynk IoT Definitions ---
#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_BLYNK_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include <time.h>
#include <math.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "SolarTracker.h"
#include "EnvMonitor.h"
#include "DisplayManager.h"
#include "air_quality_model.h"
#include "temperature_forecast_model.h"
#include "DashboardPage.h"

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// --- Pin Definitions for ESP32 ---
#define LDR_TL 36 // VP (ADC1)
#define LDR_TR 39 // VN (ADC1)
#define LDR_DL 34 // (ADC1)
#define LDR_DR 35 // (ADC1)
#define SERVO_H 25
#define SERVO_V 26

// Environment Monitor Pins
#define DHT_PIN 4
#define MQ135_PIN 32
#define RAIN_PIN 33

// --- Object Instantiation ---
SolarTracker solar(LDR_TL, LDR_TR, LDR_DL, LDR_DR, SERVO_H, SERVO_V);
EnvMonitor env(DHT_PIN, MQ135_PIN, RAIN_PIN);
DisplayManager displayMgr;
Servo servoHoriz;
Servo servoVert;

// --- Task Handles & Timers ---
TaskHandle_t TaskSolarHandle = NULL;
TaskHandle_t TaskSensorsHandle = NULL;
BlynkTimer timer;

// --- Control Variables (existing behavior retained) ---
bool manualMode = false;
int manualHorizAngle = 90;
int manualVertAngle = 90;

// -----------------------------------------------------------------------------
// TinyML additions: Air Quality classification + 6-horizon temperature model.
// The original solar tracker, manual mode, sensor reads, weather-state logic,
// and original Blynk V3-V8 datapoints are retained.
// -----------------------------------------------------------------------------
static constexpr unsigned long FORECAST_SAMPLE_INTERVAL_MS = 60UL * 60UL * 1000UL;
static constexpr uint8_t FORECAST_PAST_HOURS_REQUIRED = 5;

// Stores the five prior hourly samples. Index 0 is the most recent prior hour.
static float pastTemperatureC[FORECAST_PAST_HOURS_REQUIRED] = {0};
static float pastHumidityPercent[FORECAST_PAST_HOURS_REQUIRED] = {0};
static uint8_t pastHoursCount = 0;
static bool hourlyBaselineInitialized = false;
static float lastHourlyTemperatureC = 0.0f;
static float lastHourlyHumidityPercent = 0.0f;
static unsigned long lastHourlySampleMs = 0;

// Shared between the sensor task and Blynk loop; keep multi-value reads consistent.
static portMUX_TYPE aiResultMux = portMUX_INITIALIZER_UNLOCKED;
static AirQualityClass aiAirQualityClass = AIR_QUALITY_GOOD;
static float aiTemperatureForecastC[TEMPERATURE_FORECAST_HORIZONS] = {0};
static bool aiOutputsReady = false;
static bool aiForecastHistoryReady = false;
static uint8_t aiPastHoursCountForBlynk = 0;

static void addHourlyHistorySample(float currentTempC, float currentHumidityPercent) {
    const unsigned long nowMs = millis();

    if (!hourlyBaselineInitialized) {
        // Seed with the first valid sensor reading. Until real history exists,
        // missing lags are filled with the oldest available value and flagged.
        lastHourlyTemperatureC = currentTempC;
        lastHourlyHumidityPercent = currentHumidityPercent;
        lastHourlySampleMs = nowMs;
        hourlyBaselineInitialized = true;
        pastHoursCount = 0;
        return;
    }

    if (nowMs - lastHourlySampleMs >= FORECAST_SAMPLE_INTERVAL_MS) {
        for (int i = FORECAST_PAST_HOURS_REQUIRED - 1; i > 0; --i) {
            pastTemperatureC[i] = pastTemperatureC[i - 1];
            pastHumidityPercent[i] = pastHumidityPercent[i - 1];
        }

        // Record the last hour's representative reading before replacing it.
        pastTemperatureC[0] = lastHourlyTemperatureC;
        pastHumidityPercent[0] = lastHourlyHumidityPercent;
        if (pastHoursCount < FORECAST_PAST_HOURS_REQUIRED) {
            ++pastHoursCount;
        }

        lastHourlyTemperatureC = currentTempC;
        lastHourlyHumidityPercent = currentHumidityPercent;
        lastHourlySampleMs = nowMs;
    }
}

static void calculateAIResults(float tempC, float humidityPercent, int mq135Raw) {
    if (!isfinite(tempC) || !isfinite(humidityPercent) ||
        tempC < -40.0f || tempC > 85.0f ||
        humidityPercent < 0.0f || humidityPercent > 100.0f ||
        (tempC == 0.0f && humidityPercent == 0.0f)) {
        return; // Avoid using uninitialized/invalid DHT readings.
    }

    // Model 1: classification from the three features used during training.
    const AirQualityClass predictedAirClass =
        predictAirQualityClass(tempC, humidityPercent, static_cast<float>(mq135Raw));

    // Model 2: six direct temperature horizons. Inputs follow the header's exact contract:
    // [T now, T -1h ... T -5h, H now, H -1h ... H -5h, hour_sin, hour_cos, month_sin, month_cos].
    addHourlyHistorySample(tempC, humidityPercent);

    float features[TEMPERATURE_FORECAST_FEATURE_COUNT] = {0};
    features[0] = tempC;
    features[6] = humidityPercent;

    for (int lag = 1; lag <= 5; ++lag) {
        if (pastHoursCount >= static_cast<uint8_t>(lag)) {
            features[lag] = pastTemperatureC[lag - 1];
            features[6 + lag] = pastHumidityPercent[lag - 1];
        } else if (pastHoursCount > 0) {
            // Bootstrap missing early-hour lags using the oldest available sample.
            // The output is marked as warming up until all five prior-hour lags exist.
            features[lag] = pastTemperatureC[pastHoursCount - 1];
            features[6 + lag] = pastHumidityPercent[pastHoursCount - 1];
        } else {
            // Immediately after boot there are no prior-hour observations yet.
            features[lag] = tempC;
            features[6 + lag] = humidityPercent;
        }
    }

    // Use local Egypt time to align hour/month features with the project location.
    // If NTP has not synchronized yet, use a deterministic fallback; the network
    // time normally becomes available shortly after Wi-Fi connects.
    int hourValue = 0;
    int monthValue = 1;
    const time_t nowEpoch = time(nullptr);
    if (nowEpoch > 1672531200) { // At least 2023-01-01: likely synchronized.
        struct tm localTimeInfo;
        if (localtime_r(&nowEpoch, &localTimeInfo) != nullptr) {
            hourValue = localTimeInfo.tm_hour;
            monthValue = localTimeInfo.tm_mon + 1;
        }
    }

    const float hourAngle = (2.0f * PI * static_cast<float>(hourValue)) / 24.0f;
    const float monthAngle = (2.0f * PI * static_cast<float>(monthValue - 1)) / 12.0f;
    features[12] = sinf(hourAngle);
    features[13] = cosf(hourAngle);
    features[14] = sinf(monthAngle);
    features[15] = cosf(monthAngle);

    float localForecast[TEMPERATURE_FORECAST_HORIZONS] = {0};
    predictTemperature6H(features, localForecast);

    const bool completeHistory = (pastHoursCount >= FORECAST_PAST_HOURS_REQUIRED);
    portENTER_CRITICAL(&aiResultMux);
    aiAirQualityClass = predictedAirClass;
    for (int i = 0; i < TEMPERATURE_FORECAST_HORIZONS; ++i) {
        aiTemperatureForecastC[i] = localForecast[i];
    }
    aiOutputsReady = true;
    aiForecastHistoryReady = completeHistory;
    aiPastHoursCountForBlynk = pastHoursCount;
    portEXIT_CRITICAL(&aiResultMux);

    displayMgr.setAIResults(localForecast[0], airQualityClassName(predictedAirClass),
                            true, completeHistory, pastHoursCount);
}

// Existing Blynk virtual pin handlers retained.
BLYNK_WRITE(V0) {
    manualMode = param.asInt();
}

BLYNK_WRITE(V1) {
    manualHorizAngle = param.asInt();
    if (manualMode) {
        servoHoriz.write(manualHorizAngle);
    }
}

BLYNK_WRITE(V2) {
    manualVertAngle = param.asInt();
    if (manualMode) {
        servoVert.write(manualVertAngle);
    }
}

// Existing sensor telemetry to Blynk; V3-V8 retain their original meanings.
void sendSensorDataToBlynk() {
    if (Blynk.connected()) {
        Blynk.virtualWrite(V3, env.getTemperature());
        Blynk.virtualWrite(V4, env.getHumidity());
        Blynk.virtualWrite(V5, env.getAirQuality());
        Blynk.virtualWrite(V6, env.getRainLevel());
        Blynk.virtualWrite(V7, manualMode ? manualHorizAngle : solar.getAngleHoriz());
        Blynk.virtualWrite(V8, manualMode ? manualVertAngle : solar.getAngleVert());
    }
}

// New AI telemetry. Configure these additional Virtual Pins in the Blynk dashboard.
// V9 = predicted air-quality class; V10-V15 = +1h ... +6h temperature;
// V16 = 1 when five prior-hour samples are available, otherwise 0;
// V17 = number of prior-hour samples collected (0-5).
void sendAIResultsToBlynk() {
    if (!Blynk.connected()) return;

    AirQualityClass airClassCopy;
    float forecastCopy[TEMPERATURE_FORECAST_HORIZONS];
    bool outputsReadyCopy;
    bool historyReadyCopy;
    uint8_t pastHoursCountCopy;

    portENTER_CRITICAL(&aiResultMux);
    airClassCopy = aiAirQualityClass;
    for (int i = 0; i < TEMPERATURE_FORECAST_HORIZONS; ++i) {
        forecastCopy[i] = aiTemperatureForecastC[i];
    }
    outputsReadyCopy = aiOutputsReady;
    historyReadyCopy = aiForecastHistoryReady;
    pastHoursCountCopy = aiPastHoursCountForBlynk;
    portEXIT_CRITICAL(&aiResultMux);

    if (!outputsReadyCopy) {
        Blynk.virtualWrite(V9, "Waiting for sensors");
        Blynk.virtualWrite(V16, 0);
        Blynk.virtualWrite(V17, 0);
        return;
    }

    Blynk.virtualWrite(V9, airQualityClassName(airClassCopy));
    for (int i = 0; i < TEMPERATURE_FORECAST_HORIZONS; ++i) {
        Blynk.virtualWrite(V10 + i, forecastCopy[i]);
    }
    Blynk.virtualWrite(V16, historyReadyCopy ? 1 : 0);
    Blynk.virtualWrite(V17, pastHoursCountCopy);
}

const char* determineWeatherState(int rain, float hum, int prevRain) {
    if (rain > 5) return "Raining";
    if (prevRain > 5 && rain == 0) return "Wiped";
    if (hum > 85.0f && rain == 0) return "Coming Rain / Drying";
    if (manualMode) return "Manual Mode";
    return "Clear";
}

// -----------------------------------------------------------------------------
// Local Web Dashboard Server (Port 80) + mDNS (http://solar-tracker.local)
// Purely additive REST API over Wi-Fi; existing Blynk/OLED/tracker behavior unchanged.
// -----------------------------------------------------------------------------
static WebServer server(80);
static portMUX_TYPE webTelemetryMux = portMUX_INITIALIZER_UNLOCKED;

struct WebTelemetrySnapshot {
    float temperature = 0.0f;
    float humidity = 0.0f;
    int airQualityRaw = 0;
    int rainLevel = 0;
    int ldrAvg = 0;
    int angleH = 90;
    int angleV = 90;
    char weatherState[32] = "Clear";
};

static WebTelemetrySnapshot webTelemetry;

static void updateWebTelemetrySnapshot(float temp, float hum, int air, int rain,
                                       int ldrAvg, int hAngle, int vAngle,
                                       const char* stateStr) {
    if (stateStr == nullptr) {
        stateStr = "Clear";
    }
    portENTER_CRITICAL(&webTelemetryMux);
    webTelemetry.temperature = isfinite(temp) ? temp : 0.0f;
    webTelemetry.humidity = isfinite(hum) ? hum : 0.0f;
    webTelemetry.airQualityRaw = air;
    webTelemetry.rainLevel = rain;
    webTelemetry.ldrAvg = ldrAvg;
    webTelemetry.angleH = hAngle;
    webTelemetry.angleV = vAngle;
    snprintf(webTelemetry.weatherState, sizeof(webTelemetry.weatherState), "%s", stateStr);
    portEXIT_CRITICAL(&webTelemetryMux);
}

static void sendCorsHeaders() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    server.sendHeader("Access-Control-Allow-Private-Network", "true");
}

static void handleCorsPreflight() {
    sendCorsHeaders();
    server.send(204);
}

static bool isJsonTokenBoundary(const String& json, int idx) {
    if (idx >= static_cast<int>(json.length())) {
        return true;
    }
    const char c = json[idx];
    return c == ',' || c == '}' || c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '"';
}

static bool parseBoolString(String val, bool& outVal) {
    val.trim();
    val.toLowerCase();
    if (val == "true" || val == "1" || val == "on" || val == "yes") {
        outVal = true;
        return true;
    }
    if (val == "false" || val == "0" || val == "off" || val == "no") {
        outVal = false;
        return true;
    }
    return false;
}

static bool parseIntString(String val, int& outVal) {
    val.trim();
    if (val.length() == 0) {
        return false;
    }
    const char* startPtr = val.c_str();
    char* endPtr = nullptr;
    float parsed = strtof(startPtr, &endPtr);
    if (endPtr == startPtr || !isfinite(parsed)) {
        return false;
    }
    while (*endPtr == ' ' || *endPtr == '\t') {
        ++endPtr;
    }
    if (*endPtr != '\0') {
        return false;
    }
    outVal = static_cast<int>(lroundf(parsed));
    return true;
}

static bool findJsonKeyValueStart(const String& json, const char* key, int& valueStartOut) {
    String quotedKey = String("\"") + key + "\"";
    int searchFrom = 0;
    while (true) {
        int keyIdx = json.indexOf(quotedKey, searchFrom);
        if (keyIdx < 0) {
            return false;
        }
        int pos = keyIdx + quotedKey.length();
        while (pos < static_cast<int>(json.length()) &&
               (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) {
            ++pos;
        }
        if (pos < static_cast<int>(json.length()) && json[pos] == ':') {
            ++pos;
            while (pos < static_cast<int>(json.length()) &&
                   (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) {
                ++pos;
            }
            valueStartOut = pos;
            return true;
        }
        searchFrom = keyIdx + quotedKey.length();
    }
}

static bool extractJsonBoolField(const String& json, const char* key, bool& outVal) {
    int pos = 0;
    if (!findJsonKeyValueStart(json, key, pos)) {
        return false;
    }
    if (json.startsWith("true", pos) && isJsonTokenBoundary(json, pos + 4)) {
        outVal = true;
        return true;
    }
    if (json.startsWith("\"true\"", pos) && isJsonTokenBoundary(json, pos + 6)) {
        outVal = true;
        return true;
    }
    if (json.startsWith("false", pos) && isJsonTokenBoundary(json, pos + 5)) {
        outVal = false;
        return true;
    }
    if (json.startsWith("\"false\"", pos) && isJsonTokenBoundary(json, pos + 7)) {
        outVal = false;
        return true;
    }
    if (pos < static_cast<int>(json.length())) {
        if (json[pos] == '1' && isJsonTokenBoundary(json, pos + 1)) {
            outVal = true;
            return true;
        }
        if (json[pos] == '0' && isJsonTokenBoundary(json, pos + 1)) {
            outVal = false;
            return true;
        }
    }
    return false;
}

static bool extractJsonIntField(const String& json, const char* key, int& outVal) {
    int pos = 0;
    if (!findJsonKeyValueStart(json, key, pos)) {
        return false;
    }
    if (pos < static_cast<int>(json.length()) && json[pos] == '"') {
        ++pos;
    }
    if (pos >= static_cast<int>(json.length())) {
        return false;
    }
    const char* startPtr = json.c_str() + pos;
    char* endPtr = nullptr;
    float parsed = strtof(startPtr, &endPtr);
    if (endPtr == startPtr || !isfinite(parsed)) {
        return false;
    }
    outVal = static_cast<int>(lroundf(parsed));
    return true;
}

static void handleDashboardPage() {
    sendCorsHeaders();
    server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML, sizeof(DASHBOARD_HTML) - 1);
}

static void handleApiInfo() {
    sendCorsHeaders();
    const String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : String("0.0.0.0");
    char json[256];
    snprintf(json, sizeof(json),
             "{\"status\":\"online\",\"device\":\"ESP32 Dual-Axis Solar Tracker\","
             "\"ipAddress\":\"%s\",\"endpoints\":[\"/\",\"/api/info\",\"/api/data\",\"/api/control\"]}",
             ipStr.c_str());
    server.send(200, "application/json", json);
}

static void handleApiData() {
    sendCorsHeaders();

    WebTelemetrySnapshot telemetryCopy;
    portENTER_CRITICAL(&webTelemetryMux);
    telemetryCopy = webTelemetry;
    portEXIT_CRITICAL(&webTelemetryMux);

    AirQualityClass airClassCopy;
    float forecastCopy[TEMPERATURE_FORECAST_HORIZONS];
    bool outputsReadyCopy;
    bool historyReadyCopy;
    uint8_t pastHoursCountCopy;

    portENTER_CRITICAL(&aiResultMux);
    airClassCopy = aiAirQualityClass;
    for (int i = 0; i < TEMPERATURE_FORECAST_HORIZONS; ++i) {
        forecastCopy[i] = isfinite(aiTemperatureForecastC[i]) ? aiTemperatureForecastC[i] : 0.0f;
    }
    outputsReadyCopy = aiOutputsReady;
    historyReadyCopy = aiForecastHistoryReady;
    pastHoursCountCopy = aiPastHoursCountForBlynk;
    portEXIT_CRITICAL(&aiResultMux);

    const bool currentManualMode = manualMode;
    const int angleH = currentManualMode ? manualHorizAngle : telemetryCopy.angleH;
    const int angleV = currentManualMode ? manualVertAngle : telemetryCopy.angleV;

    const char* weatherStateStr = telemetryCopy.weatherState;
    if (currentManualMode && strcmp(weatherStateStr, "Clear") == 0) {
        weatherStateStr = "Manual Mode";
    } else if (!currentManualMode && strcmp(weatherStateStr, "Manual Mode") == 0) {
        weatherStateStr = "Clear";
    }

    const char* airClassStr = outputsReadyCopy ? airQualityClassName(airClassCopy) : "Waiting for sensors";
    const long rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0L;
    const String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : String("0.0.0.0");
    const unsigned long uptimeSec = millis() / 1000UL;

    char json[640];
    snprintf(json, sizeof(json),
             "{\"temperature\":%.2f,\"humidity\":%.2f,\"airQualityRaw\":%d,"
             "\"rainLevel\":%d,\"ldrAvg\":%d,\"weatherState\":\"%s\","
             "\"manualMode\":%s,\"angleH\":%d,\"angleV\":%d,"
             "\"aiReady\":%s,\"airQualityClass\":\"%s\","
             "\"tempForecast6h\":[%.2f,%.2f,%.2f,%.2f,%.2f,%.2f],"
             "\"historyReady\":%s,\"pastHoursCount\":%u,"
             "\"wifiRssi\":%ld,\"ipAddress\":\"%s\",\"uptimeSec\":%lu}",
             telemetryCopy.temperature,
             telemetryCopy.humidity,
             telemetryCopy.airQualityRaw,
             telemetryCopy.rainLevel,
             telemetryCopy.ldrAvg,
             weatherStateStr,
             currentManualMode ? "true" : "false",
             angleH,
             angleV,
             outputsReadyCopy ? "true" : "false",
             airClassStr,
             forecastCopy[0], forecastCopy[1], forecastCopy[2],
             forecastCopy[3], forecastCopy[4], forecastCopy[5],
             historyReadyCopy ? "true" : "false",
             static_cast<unsigned int>(pastHoursCountCopy),
             rssi,
             ipStr.c_str(),
             uptimeSec);

    server.send(200, "application/json", json);
}

static void handleApiControl() {
    sendCorsHeaders();

    bool modeUpdated = false;
    bool hUpdated = false;
    bool vUpdated = false;
    bool newMode = manualMode;
    int newH = manualHorizAngle;
    int newV = manualVertAngle;

    if (server.hasArg("plain")) {
        const String body = server.arg("plain");
        if (body.length() > 0) {
            bool parsedBool = false;
            int parsedInt = 0;
            if (extractJsonBoolField(body, "manualMode", parsedBool)) {
                newMode = parsedBool;
                modeUpdated = true;
            }
            if (extractJsonIntField(body, "angleH", parsedInt) ||
                extractJsonIntField(body, "manualHorizAngle", parsedInt)) {
                newH = parsedInt;
                hUpdated = true;
            }
            if (extractJsonIntField(body, "angleV", parsedInt) ||
                extractJsonIntField(body, "manualVertAngle", parsedInt)) {
                newV = parsedInt;
                vUpdated = true;
            }
        }
    }

    if (server.hasArg("manualMode")) {
        bool parsedBool = false;
        if (parseBoolString(server.arg("manualMode"), parsedBool)) {
            newMode = parsedBool;
            modeUpdated = true;
        }
    }
    if (server.hasArg("angleH") || server.hasArg("manualHorizAngle")) {
        const String argVal = server.hasArg("angleH") ? server.arg("angleH") : server.arg("manualHorizAngle");
        int parsedInt = 0;
        if (parseIntString(argVal, parsedInt)) {
            newH = parsedInt;
            hUpdated = true;
        }
    }
    if (server.hasArg("angleV") || server.hasArg("manualVertAngle")) {
        const String argVal = server.hasArg("angleV") ? server.arg("angleV") : server.arg("manualVertAngle");
        int parsedInt = 0;
        if (parseIntString(argVal, parsedInt)) {
            newV = parsedInt;
            vUpdated = true;
        }
    }

    if (!modeUpdated && !hUpdated && !vUpdated) {
        server.send(400, "application/json",
                    "{\"ok\":false,\"error\":\"Provide manualMode, angleH, or angleV\"}");
        return;
    }

    const bool prevMode = manualMode;
    manualMode = newMode;

    if (hUpdated) {
        manualHorizAngle = constrain(newH, 0, 180);
    } else if (!prevMode && manualMode) {
        manualHorizAngle = constrain(solar.getAngleHoriz(), 0, 180);
    }

    if (vUpdated) {
        manualVertAngle = constrain(newV, 0, 180);
    } else if (!prevMode && manualMode) {
        manualVertAngle = constrain(solar.getAngleVert(), 0, 180);
    }

    if (manualMode) {
        if (hUpdated || !prevMode) {
            servoHoriz.write(manualHorizAngle);
        }
        if (vUpdated || !prevMode) {
            servoVert.write(manualVertAngle);
        }
    }

    const int activeH = manualMode ? manualHorizAngle : solar.getAngleHoriz();
    const int activeV = manualMode ? manualVertAngle : solar.getAngleVert();

    char json[256];
    snprintf(json, sizeof(json),
             "{\"ok\":true,\"manualMode\":%s,\"manualHorizAngle\":%d,\"manualVertAngle\":%d,"
             "\"angleH\":%d,\"angleV\":%d}",
             manualMode ? "true" : "false",
             manualHorizAngle,
             manualVertAngle,
             activeH,
             activeV);

    server.send(200, "application/json", json);
}

static void initWebDashboardServer() {
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n=== Local Web Dashboard Ready ===");
        Serial.print("ESP32 IP Address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Open in Phone/PC: http://");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\n[WebServer] Warning: Wi-Fi not connected yet.");
    }

    if (MDNS.begin("solar-tracker")) {
        MDNS.addService("http", "tcp", 80);
        Serial.println("mDNS Address:     http://solar-tracker.local");
    } else {
        Serial.println("[mDNS] Failed to start mDNS responder. Use the ESP32 IP address above.");
    }
    Serial.println("=====================================\n");

    server.on("/", HTTP_GET, handleDashboardPage);
    server.on("/", HTTP_OPTIONS, handleCorsPreflight);
    server.on("/api/info", HTTP_GET, handleApiInfo);
    server.on("/api/info", HTTP_OPTIONS, handleCorsPreflight);
    server.on("/api/data", HTTP_GET, handleApiData);
    server.on("/api/data", HTTP_OPTIONS, handleCorsPreflight);
    server.on("/api/control", HTTP_POST, handleApiControl);
    server.on("/api/control", HTTP_OPTIONS, handleCorsPreflight);
    server.onNotFound([]() {
        sendCorsHeaders();
        if (server.method() == HTTP_OPTIONS) {
            server.send(204);
            return;
        }
        server.send(404, "application/json", "{\"error\":\"Not found\"}");
    });

    server.begin();
}

void vTaskSolarTracker(void *pvParameters) {
    solar.init();
    for (;;) {
        if (!manualMode) {
            int dynamicDelayMs = solar.track();
            vTaskDelay(pdMS_TO_TICKS(dynamicDelayMs));
        } else {
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

void vTaskEnvMonitor(void *pvParameters) {
    env.init();
    displayMgr.init();
    int lastRainVal = 0;

    for (;;) {
        env.readSensors();

        int hAngle = manualMode ? manualHorizAngle : solar.getAngleHoriz();
        int vAngle = manualMode ? manualVertAngle : solar.getAngleVert();

        float temp = env.getTemperature();
        float hum = env.getHumidity();
        int air = env.getAirQuality();
        int rain = env.getRainLevel();
        int ldrAvg = (analogRead(LDR_TL) + analogRead(LDR_TR) + analogRead(LDR_DL) + analogRead(LDR_DR)) / 4;

        // Add AI predictions without changing the existing weather-state decision logic.
        calculateAIResults(temp, hum, air);

        const char* currentState = determineWeatherState(rain, hum, lastRainVal);

        Serial.printf("Temp: %.1fC | Hum: %.1f%% | Air: %d | Rain: %d | LDR: %d | State: %s | Horiz: %d | Vert: %d\n",
                      temp, hum, air, rain, ldrAvg, currentState, hAngle, vAngle);

        displayMgr.updateScreen(temp, hum, air, rain, ldrAvg, hAngle, vAngle, currentState);

        updateWebTelemetrySnapshot(temp, hum, air, rain, ldrAvg, hAngle, vAngle, currentState);

        lastRainVal = rain;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n--- Starting ESP32 Solar Tracker with Blynk + TinyML ---");

    servoHoriz.attach(SERVO_H);
    servoVert.attach(SERVO_V);

    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass, "blynk.cloud", 80);

    // Synchronize hour/month Features used by the temperature model.
    // Cairo/Egypt time zone; this is non-blocking after Wi-Fi is connected.
    configTzTime("EET-2EEST,M4.5.5/0,M10.5.4/24", "pool.ntp.org", "time.google.com");

    initWebDashboardServer();

    timer.setInterval(2500L, sendSensorDataToBlynk); // Existing interval retained.
    timer.setInterval(5000L, sendAIResultsToBlynk);   // New AI broadcast.

    xTaskCreate(vTaskSolarTracker, "Solar Task", 4096, NULL, 2, &TaskSolarHandle);
    xTaskCreate(vTaskEnvMonitor, "Sensor Task", 4096, NULL, 1, &TaskSensorsHandle);
}

void loop() {
    Blynk.run();
    timer.run();
    server.handleClient();
}
