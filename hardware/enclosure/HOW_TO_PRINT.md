# 3D-Printable ESP32 Solar Tracker Box (Flat Tracker Deck)

A custom three-part **Flat-Roof Electronics Enclosure + Angled Rain Sensor Stand** designed so your **ESP32 Perfboard, DHT11, MQ135, and 0.96" OLED** fit neatly underneath while your **Dual-Axis Solar Tracker sits directly on top of the flat roof**.

## Files in This Folder

1. **`weather_house_base.stl`** — Main ventilated box (`114 × 102 × 62 mm` outer with collar; `108 × 96 × 55 mm` internal cavity).
2. **`weather_house_roof.stl`** — Rigid **`5.0 mm` thick flat top roof deck (`124 × 112 mm`)** with overhanging drip skirt and a **`28 × 10 mm` rear cable drop-through slot** for the solar tracker wires. *(Exported upside-down so it prints flat with zero supports!)*
3. **`rain_sensor_stand.stl`** — Separate **`30°` angled wedge stand** (`49 × 54.5 mm`) for your `40 × 54 mm` red rain sensor (keeps it tilted for fast drainage and easy placement beside the tracker or next to the box).
4. **`enclosure_preview.png`** — Multi-angle 3D preview of all 3 parts and assembled box.
5. **`generate_enclosure.py`** — Parametric Python script (edit `INNER_W`, `INNER_D`, or `ROOF_EAVE_X/Y` and re-run to resize anytime).

---

## Internal Space & Cutouts

- **Inside Cavity (`108 × 96 × 55 mm`):** Fits `70×90 mm` or `80×90 mm` perfboards with ESP32 + tall jumper wires, plus **4 corner PCB ledges (`4 mm` tall)** keeping bottom solder pins off the floor.
- **Front Wall (`0.96" OLED` Window):** `26.2 × 15.0 mm` centered cutout.
- **Right Wall (Sensor Airflow Bay):** 6 vertical ventilation slots (`4.5 × 28 mm`) for **DHT11** and **MQ135**.
- **Left Wall:** 4 cross-flow vent slots + lower **`16 × 12 mm` USB / Power port**.
- **Flat Top Roof (`weather_house_roof.stl`):**
  - `5.0 mm` solid plate carries your green dual-axis solar tracker cleanly (use double-sided foam tape or drill matching M3 holes through the deck).
  - **`28 × 10 mm` pass-through slot** near the rear drops all 4 LDR + 2 servo cables directly inside to the ESP32 perfboard (plus a `28 mm` open-top U-notch on the back wall as an alternate wire exit).

---

## Recommended Slicer Settings (Zero Supports Needed)

All three STL files print **100% support-free**:

- **Orientation:** Drop all three STLs directly onto the build plate as exported (`weather_house_roof.stl` is already upside-down on `Z = 0`).
- **Supports:** **OFF**
- **Layer Height:** `0.20 mm`
- **Walls / Perimeters:** `3–4` walls (for extra top-deck stiffness under the solar tracker)
- **Infill:** `25%` Gyroid or Grid
- **Filament:** **PETG** (recommended outdoors) or **light-colored PLA** for indoor testing.

---

## Assembly Order

1. Stick or glue your **ESP32 perfboard** onto the 4 raised corner ledges inside `weather_house_base`.
2. Mount the **0.96" OLED** behind the front `26.2 × 15.0 mm` window.
3. Place **MQ135** near the front-right vents and **DHT11** near the back-right vents.
4. Route USB/battery power through the left-side `16 × 12 mm` port.
5. Flip the printed `weather_house_roof` right-side up onto the base collar, pass the **4 LDR + 2 servo wires** from the solar tracker down through the roof's `28 × 10 mm` slot into the ESP32 board, and mount the green solar tracker onto the flat roof deck.
6. Slide the **red rain sensor** onto `rain_sensor_stand` with its **2-pin header at the top** and place it on a corner of the tracker base or beside the box.
