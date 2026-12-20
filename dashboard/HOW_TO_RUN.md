# How to Run the ESP32 Solar Tracker Web Dashboard

You can now use the dashboard **directly from your mobile phone with no laptop running** (hosted by the ESP32 itself!), or run it locally from your PC using `start_dashboard.bat`.

---

## Folder Overview

- **ESP32 Sketch Folder:**  
  `firmware/Solar_project/ Project\ESP32_TinyML_Integrated_Project\Solar_project\`  
  Contains `Solar_project.ino`, the embedded self-contained `DashboardPage.h` (`PROGMEM`), and all untouched hardware & TinyML files (`SolarTracker.*`, `EnvMonitor.*`, `DisplayManager.*`, `air_quality_model.h`, `temperature_forecast_model.h`).
- **Standalone Web Dashboard Folder:**  
  `firmware/Solar_project/ Project\IoT Dashboard\dashboard\`  
  Contains `index.html`, `styles.css`, `app.js`, `start_dashboard.bat`, and this guide.

---

## Step 1: Upload the Updated `Solar_project.ino` to Your ESP32

1. Open **Arduino IDE** on your Windows PC.
2. Click **File → Open...** and select:  
   `firmware/Solar_project/ Project\ESP32_TinyML_Integrated_Project\Solar_project\Solar_project.ino`
   > Make sure `DashboardPage.h` and all `.h`/`.cpp` files remain together inside the `Solar_project` folder. No extra Arduino libraries are needed (`WebServer.h` and `ESPmDNS.h` are built into the ESP32 board package).
3. Confirm your Wi-Fi credentials inside `Solar_project.ino` (`ssid` and `pass`) match your Wi-Fi router or phone hotspot.
4. Select your ESP32 board (**Tools → Board**) and COM port (**Tools → Port**), then click **Upload**.

---

## Step 2: Find the ESP32 Address in Serial Monitor

1. Open **Tools → Serial Monitor** (`115200` baud) and press **EN / RST** on the ESP32 once.
2. Wait for Wi-Fi and Blynk to connect. You will see:
   ```text
   === Local Web Dashboard Ready ===
   ESP32 IP Address: 192.168.1.50
   Open in Phone/PC: http://192.168.1.50
   mDNS Address:     http://solar-tracker.local
   =====================================
   ```
3. Note the **ESP32 IP Address** (for example `192.168.1.50`).

---

## Step 3A: Open Directly on Your Phone (No Laptop Needed!)

1. Connect your phone to the **same Wi-Fi network** as the ESP32 (or enable your **phone's Wi-Fi hotspot** with the same `ssid`/`pass` configured in `Solar_project.ino`).
2. Open Chrome, Safari, or any mobile browser on your phone.
3. Type **`http://192.168.1.50`** (using your ESP32's IP from Serial Monitor) or **`http://solar-tracker.local`**.
4. The full dashboard loads straight from the ESP32 flash memory—**works completely offline without internet** (charts use built-in HTML5 Canvas with zero external CDN requests) and automatically connects to the ESP32's own address!

*(Tip: On Android Chrome or iOS Safari, tap **Add to Home Screen** so the dashboard launches like a native mobile app.)*

---

## Step 3B: Or Run from Your PC (`start_dashboard.bat` / Demo Mode)

Use this option when you want to test **Demo Mode** without the ESP32 plugged in, or serve the `dashboard/` folder from your laptop:

1. Open `firmware/Solar_project/ Project\IoT Dashboard\dashboard\`.
2. Double-click **`start_dashboard.bat`**.
   - It binds Python's built-in web server to `0.0.0.0:8080` so both your PC (`http://localhost:8080`) and any phone on the same Wi-Fi (`http://<YOUR_PC_IP>:8080`, printed in the terminal window) can open it.
3. Click **Demo Mode** in the top bar to preview live simulated sensors, weather states, TinyML forecasts, and servo controls anytime.

---

## Troubleshooting

- **Phone cannot open `http://solar-tracker.local`:**
  - Android devices often do not resolve `.local` mDNS hostnames reliably. Use the numeric IP printed in Serial Monitor instead (e.g. `http://192.168.1.50`), and make sure you type **`http://`** (not `https://`).
- **Phone cannot reach the ESP32 IP:**
  - Make sure your phone and ESP32 are on the exact same Wi-Fi network (not cellular data or a guest network with client isolation).
  - If using a **phone hotspot**, remember that `Blynk.begin(...)` inside `Solar_project.ino` waits for internet access to reach `blynk.cloud` before starting the web server—keep mobile data enabled on your hotspot or wait until Serial Monitor prints `=== Local Web Dashboard Ready ===`. Once the server is running, the dashboard UI and charts work even offline.
- **Python not found when running `start_dashboard.bat`:**
  - Install Python 3 from `https://www.python.org/downloads/` and check **"Add Python to PATH"** during setup.
