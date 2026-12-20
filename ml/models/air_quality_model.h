// Auto-generated TinyML classifier. Model: Decision Tree depth 5
// Metrics: stratified 80/20 hold-out accuracy=0.970115, macro-F1=0.954492.
// Input units must match training data: Temperature (deg C), Humidity (%), MQ135 raw reading.
// Real sensor accuracy depends on MQ135 warm-up, calibration, ADC scaling and the training data distribution.
#pragma once
#include <stdint.h>
typedef enum AirQualityClass {
    AIR_QUALITY_GOOD = 0,
    AIR_QUALITY_HAZARDOUS = 1,
    AIR_QUALITY_MODERATE = 2,
    AIR_QUALITY_UNHEALTHY = 3,
} AirQualityClass;
inline AirQualityClass predictAirQualityClass(float temperatureC, float humidityPercent, float mq135Raw) {
    const float x[3] = { temperatureC, humidityPercent, mq135Raw };
    if (x[2] <= 1331.5f) {
        if (x[2] <= 1182.5f) {
            if (x[0] <= 35.1499996f) {
                return AIR_QUALITY_GOOD;
            } else {
                return AIR_QUALITY_GOOD;
            }
        } else {
            if (x[0] <= 33.9500008f) {
                return AIR_QUALITY_GOOD;
            } else {
                if (x[1] <= 61.5f) {
                    if (x[1] <= 54.0f) {
                        return AIR_QUALITY_MODERATE;
                    } else {
                        return AIR_QUALITY_GOOD;
                    }
                } else {
                    return AIR_QUALITY_MODERATE;
                }
            }
        }
    } else {
        if (x[2] <= 1686.0f) {
            if (x[1] <= 59.5f) {
                if (x[0] <= 33.7000008f) {
                    return AIR_QUALITY_GOOD;
                } else {
                    if (x[1] <= 49.5f) {
                        return AIR_QUALITY_GOOD;
                    } else {
                        return AIR_QUALITY_MODERATE;
                    }
                }
            } else {
                if (x[2] <= 1473.5f) {
                    if (x[2] <= 1417.5f) {
                        return AIR_QUALITY_GOOD;
                    } else {
                        return AIR_QUALITY_GOOD;
                    }
                } else {
                    return AIR_QUALITY_MODERATE;
                }
            }
        } else {
            if (x[0] <= 36.9500008f) {
                if (x[0] <= 33.9500008f) {
                    if (x[2] <= 1947.5f) {
                        return AIR_QUALITY_MODERATE;
                    } else {
                        return AIR_QUALITY_UNHEALTHY;
                    }
                } else {
                    if (x[2] <= 1738.5f) {
                        return AIR_QUALITY_UNHEALTHY;
                    } else {
                        return AIR_QUALITY_UNHEALTHY;
                    }
                }
            } else {
                if (x[2] <= 2489.0f) {
                    if (x[0] <= 39.6500015f) {
                        return AIR_QUALITY_MODERATE;
                    } else {
                        return AIR_QUALITY_MODERATE;
                    }
                } else {
                    return AIR_QUALITY_HAZARDOUS;
                }
            }
        }
    }
}
inline const char* airQualityClassName(AirQualityClass value) {
    switch (value) {
        case AIR_QUALITY_GOOD: return "Good";
        case AIR_QUALITY_HAZARDOUS: return "Hazardous";
        case AIR_QUALITY_MODERATE: return "Moderate";
        case AIR_QUALITY_UNHEALTHY: return "Unhealthy";
        default: return "Unknown";
    }
}
