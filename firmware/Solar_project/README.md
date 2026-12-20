# ESP32 Solar Tracker + TinyML Integration

This project adds the air-quality classifier and six-horizon temperature regressor to the supplied ESP32 solar-tracker sketch.

## What remains unchanged

- Solar tracker control and servo tracking logic.
- Manual servo control through Blynk V0-V2.
- Existing sensor sampling and weather-state decision logic.
- Existing Blynk telemetry V3-V8.
- Original OLED screen layout. The new AI page rotates in between the original screen rather than replacing its contents.

## New AI outputs

### OLED

The OLED alternates between:
- Original solar/environment screen for approximately 5 seconds.
- Compact AI page for approximately 3 seconds, showing the next-hour temperature prediction, predicted air-quality class, and hourly-history readiness.

### Blynk virtual pins

Create the following additional datastreams/widgets in your Blynk template:

| Virtual pin | Value |
|---|---|
| V9 | Air-quality class string: Good / Moderate / Unhealthy / Hazardous |
| V10 | Temperature prediction +1 hour (°C) |
| V11 | Temperature prediction +2 hours (°C) |
| V12 | Temperature prediction +3 hours (°C) |
| V13 | Temperature prediction +4 hours (°C) |
| V14 | Temperature prediction +5 hours (°C) |
| V15 | Temperature prediction +6 hours (°C) |
| V16 | `1` when five prior hourly samples exist, else `0` |
| V17 | Number of prior hourly samples collected (0-5) |

The AI outputs are broadcast every 5 seconds. Existing V3-V8 remain on their original 2.5-second schedule.

## Model input contracts

### Air-quality classifier

`predictAirQualityClass(temperatureC, humidityPercent, mq135Raw)` uses, in order:
1. DHT11 temperature in °C
2. DHT11 relative humidity in percent
3. MQ135 ADC/raw value on the same scale as the training dataset

MQ135 warm-up and calibration strongly affect real-world classification. The dataset's host test accuracy is not a guarantee of deployed sensor accuracy.

### Temperature regressor

`predictTemperature6H(features, outputC)` expects these 16 features in this exact order:

1. Current temperature
2-6. Temperature readings from 1-5 hours earlier
7. Current relative humidity
8-12. Humidity readings from 1-5 hours earlier
13. `sin(2*pi*hour/24)`
14. `cos(2*pi*hour/24)`
15. `sin(2*pi*(month-1)/12)`
16. `cos(2*pi*(month-1)/12)`

The ESP32 records one hourly history point at a time. After boot, a forecast is produced immediately using the current reading to fill missing lags, but V16 remains `0` and the OLED says history is warming up until five prior-hour samples have been recorded. The forecast can therefore be less reliable during this warm-up period. History is RAM-only and resets after power cycling.

The sketch synchronizes time using SNTP and the Egypt timezone before time features are fully reliable. The timezone should match the timezone used when preparing the model's training data.

## Build notes

Keep all `.ino`, `.h`, and `.cpp` files together in the `Solar_project` sketch folder. The main file is named `Solar_project.ino`, matching the folder name as required by the Arduino IDE. Install the same libraries required by the original project: Blynk, ESP32Servo, DHT sensor library, Adafruit GFX, and Adafruit SSD1306. Select the target ESP32 board and upload.

This package was reviewed for integration and header syntax, but it has not been compiled against your exact Arduino board package/libraries or tested on the physical ESP32. Please build it locally and test the Blynk pin mappings and OLED rotation on the board.

**Security:** this public copy ships with placeholder credentials only (`YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, `YOUR_BLYNK_AUTH_TOKEN`, template ID/name). Fill in your own values locally and never commit real credentials.
