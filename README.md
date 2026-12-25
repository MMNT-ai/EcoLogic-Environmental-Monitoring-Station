# 🌱 EcoLogic

### IoT Solar-Powered Environmental Monitoring Station — ESP32, TinyML, Dual-Axis Solar Tracking & Live Dashboard

*An autonomous station that senses the air, follows the sun, predicts the next six hours, and serves its own dashboard — no laptop required.*

![ESP32](https://img.shields.io/badge/ESP32-Arduino-009688) ![TinyML](https://img.shields.io/badge/TinyML-On--Device-FF6F00) ![Blynk](https://img.shields.io/badge/Blynk-IoT-04C48C) ![Dashboard](https://img.shields.io/badge/Dashboard-ESP32--Hosted-1E88E5) ![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

**The Problem & Solution** · **Live Dashboard** · **TinyML Engine** · **Hardware** · **Repository Structure** · **Quick Start** · **Team**

---

## The Problem & Our Solution

Environmental monitoring usually fails in three practical ways:

1. **It needs power and attention.** A fixed sensor node on a roof or in a field dies with its battery, and a fixed solar panel wastes most of the day at the wrong angle.
2. **It reports the present, not the future.** Raw temperature and gas readings tell you what already happened — not whether the air is turning unhealthy or where the temperature is heading.
3. **It needs a computer to be useful.** If the dashboard lives on a laptop, the station is only "smart" while someone is sitting next to it.

**EcoLogic** solves all three in one self-contained station built around a single ESP32:

| Capability | How EcoLogic Solves It |
| --- | --- |
| **Dual-Axis Solar Tracking** | Four LDRs in a quadrant + two servos (azimuth & elevation) keep the panel pointed at the brightest spot, with manual override from Blynk and the web dashboard. Designed for off-grid operation with MPPT charging and BMS battery protection. |
| **Multi-Parameter Sensing** | DHT11 (temperature & humidity), MQ135 (air quality / hazardous gas), rain sensor, and LDR light intensity — sampled continuously and shown on a 0.96" OLED that rotates between the environment screen and the AI page. |
| **On-Device TinyML** | Two models run **on the ESP32 itself**, exported as plain C++ headers: an air-quality classifier (**97.01%** hold-out accuracy) and a direct 6-horizon temperature forecaster (**MAE 1.78 °C**). No cloud inference, no round trip. |
| **Self-Hosted Dashboard + Blynk** | The ESP32 serves the full dashboard from its own flash (`http://solar-tracker.local` or its IP) — charts, TinyML insights, forecast, and servo control from any phone on the same network, fully offline. Blynk telemetry (V3–V17) covers remote monitoring. |
| **Real Hardware, End to End** | Custom PCB design, a parametric 3D-printed ventilated enclosure with a flat tracker deck, and a 30° rain-sensor stand — all files included and print-ready with zero supports. |

---

## Live Dashboard Showcase

![EcoLogic Dashboard](assets/dashboard.png)

*Live sensor cards, TinyML AI insights (predicted air quality + 6-hour forecast with warm-up state), and dual-axis tracker gauges with manual servo override — served directly by the ESP32.*

| 3D-Printed Enclosure | Custom PCB |
| --- | --- |
| ![Enclosure Preview](assets/enclosure_preview.png) | ![PCB](assets/pcb_1.jpg) |

---

## TinyML Engine (Verified Benchmarks)

Both models are trained in [`ml/notebooks/ESP32_TinyML_AirQuality_and_Temperature_Forecasting.ipynb`](ml/notebooks/ESP32_TinyML_AirQuality_and_Temperature_Forecasting.ipynb) and exported to dependency-free C++ headers that drop straight into the firmware sketch.

| Model | Architecture | Data | Verified Hold-Out Results |
| --- | --- | --- | --- |
| **Air-Quality Classifier** (Good / Moderate / Unhealthy / Hazardous) | Decision Tree, depth 5, 37 nodes — selected over the compared candidates for ESP32 size | 2,171 labeled samples (temperature, humidity, MQ135) · 1,736 train / 435 test | **Accuracy 97.01%** · **Macro-F1 0.9545** |
| **6-Hour Temperature Forecaster** (+1h … +6h, direct multi-horizon) | Linear Regression on 16 features: current + 5 hourly lags of temperature & humidity, hour/month sin-cos — **408-byte** payload | 526,080 hourly weather rows → 26,293 forecast rows · chronological hold-out 21,034 / 5,259 | **MAE 1.78 °C** across the six horizons |

Honest limits, documented in the notebook and [`docs/MODEL_AND_DATA_PROVENANCE.md`](docs/MODEL_AND_DATA_PROVENANCE.md): MQ135 warm-up and calibration strongly affect real-world classification, the forecast warms up over the first five hours after boot (history is RAM-only), and the training weather data has no calibrated raw MQ135/rain/LDR channels — so the forecaster uses only the sensor-aligned features that actually exist.

---

## Hardware

| Component | Role |
| --- | --- |
| ESP32 dev board | Main MCU — sensing, tracking, TinyML inference, Blynk, and the self-hosted web dashboard |
| DHT11 | Temperature & humidity |
| MQ135 | Air quality / hazardous gas |
| Rain / water sensor | Rainfall detection (on the 30° stand for fast drainage) |
| 4× LDR + 2× servo | Dual-axis solar tracking (azimuth & elevation) |
| 0.96" OLED (SSD1306) | Rotating environment + AI display |
| Solar panel + MPPT + BMS + 18650 | Off-grid power chain |
| Custom PCB | [`hardware/pcb/`](hardware/pcb/) — design files and board photos |
| 3D-printed enclosure | [`hardware/enclosure/`](hardware/enclosure/) — parametric generator script, STL files, and print guide |

**Pin map (firmware):** LDRs on GPIO 36/39/34/35 · servos on 25/26 · DHT11 on 4 · MQ135 on 32 · rain on 33.

---

## Repository Structure

```
EcoLogic-Environmental-Monitoring-Station/
├── README.md                  # This file
├── LICENSE                    # MIT License
├── requirements.txt           # Python deps for the ML notebook
├── firmware/Solar_project/    # ESP32 sketch: tracker, sensors, OLED, Blynk,
│                              #   TinyML headers, embedded dashboard page
├── ml/
│   ├── notebooks/             # Training + C++ export notebook
│   ├── data/                  # Air-quality dataset (weather set documented, not shipped)
│   └── models/                # Exported air_quality_model.h / temperature_forecast_model.h
├── dashboard/                 # Standalone web dashboard (index/styles/app + launcher)
├── hardware/
│   ├── pcb/                   # PCB design files
│   └── enclosure/             # STL files, parametric generator, print guide
├── docs/                      # Project handbook + model/data provenance
├── presentation/              # Final presentation deck
└── assets/                    # Logo, dashboard screenshot, enclosure & PCB photos
```

---

## Quick Start

### Option A — Flash the Station (Arduino IDE)

1. Open `firmware/Solar_project/Solar_project.ino` in the Arduino IDE (keep all `.h`/`.cpp` files beside it).
2. Fill in your own credentials in the sketch — this public copy ships with placeholders only:
   `YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, `YOUR_BLYNK_TEMPLATE_ID`, `YOUR_BLYNK_TEMPLATE_NAME`, `YOUR_BLYNK_AUTH_TOKEN`. Never commit real credentials.
3. Install the libraries: **Blynk**, **ESP32Servo**, **DHT sensor library**, **Adafruit GFX**, **Adafruit SSD1306**.
4. Select your ESP32 board and port, upload, then open Serial Monitor at `115200` baud to get the dashboard IP / `http://solar-tracker.local`.

Full pin mapping, Blynk datastreams (V0–V17), and model input contracts: [`firmware/Solar_project/README.md`](firmware/Solar_project/README.md) · [`dashboard/HOW_TO_RUN.md`](dashboard/HOW_TO_RUN.md)

### Option B — Dashboard Demo on Your PC (No Hardware)

```bat
cd dashboard
start_dashboard.bat
```

Then open `http://localhost:8080` and hit **Demo Mode** to preview simulated sensors, TinyML forecasts, and servo controls.

### Option C — Retrain the Models

```bash
pip install -r requirements.txt
jupyter notebook ml/notebooks/ESP32_TinyML_AirQuality_and_Temperature_Forecasting.ipynb
```

The notebook compares candidate models, reports hold-out metrics, and re-exports the C++ headers. The large hourly weather CSV (526,080 rows) is documented in [`docs/MODEL_AND_DATA_PROVENANCE.md`](docs/MODEL_AND_DATA_PROVENANCE.md) and is not shipped in this repo; place it beside the notebook to retrain the forecaster.

### Option D — Print the Enclosure

Drop the three STLs in [`hardware/enclosure/`](hardware/enclosure/) onto the build plate as exported — zero supports, 0.20 mm layers, PETG recommended outdoors. Details: [`hardware/enclosure/HOW_TO_PRINT.md`](hardware/enclosure/HOW_TO_PRINT.md)

---

## Engineering Team — EcoLogic (Team 5)

Maker Internship Program 26 · EME Creativa × OIS · Mentor: Eng. Mahmoud Mohamed

| Engineer | Core Ownership |
| --- | --- |
| **Mohamed Mostafa Nasr** (Leader) | AI model training & data preprocessing · System hardware design |
| Ali Tamer Mohsen | Digital fabrication · Embedded firmware · Tracker structure |
| Islam Ahmed Nabil Asar | Embedded firmware · IoT |
| Hisham Hashim Abdoun | Hardware · IoT telemetry & dashboard |
| Malak Ahmed Salah | AI model training & data preprocessing · Hardware |
| Abdallah Hassan | PCB design · Embedded firmware |

## License

MIT — see [`LICENSE`](LICENSE).

---
## Mohamed Mostafa Nasr
Electronics & Communications Engineering student working across Analog IC Design, Verilog/RTL, DSP, Embedded/IoT, and AI.
- GitHub: [github.com/MMNT-ai](https://github.com/MMNT-ai)
- LinkedIn: [linkedin.com/in/mohamed-mostafa-0b732234a](https://www.linkedin.com/in/mohamed-mostafa-0b732234a)
