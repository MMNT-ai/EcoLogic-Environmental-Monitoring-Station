# Model & Data Provenance

This note records exactly what the two TinyML models were trained on, what was
verified, and what is intentionally not shipped in this repository.

## Air-quality classifier

- Dataset: `ml/data/air_quality_dataset.csv` — 2,171 rows, 4 columns
  (`Temperature`, `Humidity`, `MQ135`, `Label`), no nulls.
- Label distribution: Good 943 · Moderate 907 · Unhealthy 262 · Hazardous 59.
- Split: 1,736 train / 435 hold-out test.
- Selected model: Decision Tree, depth 5, 37 nodes.
- Verified hold-out: **accuracy 0.9701, macro-F1 0.9545**.
- Export: `ml/models/air_quality_model.h` (copied into the firmware sketch).
- Caveat: MQ135 warm-up and calibration strongly affect deployed accuracy;
  the host test accuracy is not a guarantee of field performance.

## 6-hour temperature forecaster

- Dataset: hourly weather history, 526,080 rows × 14 columns
  (timestamp, district, temperature, feels-like, humidity, rainfall, wind,
  cloud cover, condition, heatwave/heavy-rain/storm flags, sensor status).
- **This CSV (~64 MB) is not shipped in the repo.** Place
  `weather_processed.csv` beside the notebook to retrain.
- Features (16, exact order matters): current temperature + 5 hourly lags,
  current humidity + 5 hourly lags, `sin/cos` of hour and month.
- Rows used: 26,293 · chronological split 21,034 train / 5,259 test.
- Selected model: Linear Regression, direct 6-horizon output, ~408-byte payload.
- Verified hold-out: **MAE 1.78 °C**.
- Export: `ml/models/temperature_forecast_model.h`.
- Caveats: the training data has no calibrated raw MQ135, rain-sensor, or LDR
  channels, so the model uses only sensor-aligned temperature/humidity history
  plus time features. On the ESP32, history is RAM-only: forecasts run from
  boot using the current reading to fill missing lags, and reach full readiness
  after five prior hourly samples.

## Credentials

The public firmware copy contains placeholder Wi-Fi/Blynk credentials only.
Real credentials must be filled in locally and never committed.
