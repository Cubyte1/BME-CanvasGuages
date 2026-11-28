# ESP32 BME280 Canvas Gauges — Wi-Fi Environmental Dashboard

**ESP32 / PlatformIO / Arduino · BME280 environmental sensor · HTML5 Canvas gauges · Server-Sent Events · optional Si4463 radio receiver**

An ESP32-hosted environmental monitoring demonstration. The ESP32 reads **temperature and relative humidity** from a Bosch BME280 over I²C, serves a web dashboard from SPIFFS, and updates browser-based gauges using JSON and Server-Sent Events (SSE). The source also contains a separate Silicon Labs **Si4463** radio receive/decode experiment for weather-station packets.

> **Project status:** Engineering demonstration / reference code. The current webpage shows **BME280 temperature and humidity only**. Radio weather-station data are decoded primarily to the serial console and are **not integrated into the browser gauges**. The code has been reviewed for documentation, but not rebuilt or tested on hardware as part of this README update.

<p align="center">
  <a href="https://github.com/Cubyte1/BME-CanvasGuages/tree/master/data"><img src="https://img.shields.io/badge/Dashboard-HTML5%20Canvas-16697a?style=for-the-badge" alt="HTML5 Canvas dashboard"></a>
  <a href="https://platformio.org/"><img src="https://img.shields.io/badge/Build-PlatformIO-orange?style=for-the-badge" alt="PlatformIO"></a>
  <a href="https://www.espressif.com/en/products/socs/esp32"><img src="https://img.shields.io/badge/MCU-ESP32-blue?style=for-the-badge" alt="ESP32"></a>
</p>

## Hardware overview

The project uses a **Bosch BME280** environmental sensor, a conventional **ESP32** development board and (in the experimental radio section) an **Si4463** receiver. These reference illustrations show relevant hardware categories; your particular board may differ.

| BME280 environmental sensor | ESP32 development board |
|:---:|:---:|
| [![BME280 sensor breakout](https://cdn-shop.adafruit.com/970x728/2652-00.jpg)](https://www.adafruit.com/product/2652) | [![ESP32 DevKitC board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/_images/esp32-devkitc-v4-front.png)](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) |
| *Illustrative Adafruit BME280 breakout* | *Illustrative Espressif development board* |

**Important:** This is a **Bosch BME280 / ESP32 project**, not a Würth WSEN or Sensor FeatherWing project. A Würth evaluation board is not needed to run the code as published. If you used Würth wireless hardware in the radio section, please add its precise part number and a photograph of the actual assembly before calling it part of the reproducible hardware build.

For the most robust GitHub display, upload photographs of **your actual assembled ESP32, BME280 and Si4463 receiver** under `docs/images/` and replace the external links. The external illustrative images are not guaranteed to remain available.

## What the project demonstrates

| Function | Implementation | Status |
| --- | --- | --- |
| Temperature | `Adafruit_BME280::readTemperature()` | Implemented; shown on linear gauge |
| Relative humidity | `Adafruit_BME280::readHumidity()` | Implemented; shown on radial gauge |
| Pressure | BME280 supports it | **Not read or displayed** in the present application |
| Wi-Fi access point | SSID `EnvMon`, IP `192.168.1.1` | Enabled by default |
| Station mode | ESP32 joins an existing Wi-Fi network | Available by changing `APMODE` and credentials |
| Web dashboard | Static HTML, CSS and JavaScript in SPIFFS | Implemented |
| Real-time updates | `/readings` JSON plus `/events` SSE | Implemented; SSE is emitted in radio-reception code |
| Si4463 radio receiver | Custom `RF4463` library, packet parsing, checksum | Present; needs matching hardware and packet source |
| Weather station metrics | Wind, rainfall, UV, remote temperature/humidity | Decoded and printed to serial; **not plotted on the dashboard** |

## System architecture

```mermaid
flowchart LR
    BME[Bosch BME280\nI²C sensor] --> ESP[ESP32\nArduino firmware]
    RF[Si4463\nradio receiver] -->|SPI / RX packets| ESP
    ESP -->|HTTP /readings| BROWSER[Phone / tablet / PC\nCanvas gauges]
    ESP -->|SSE /events| BROWSER
    ESP -->|Serial debug| USB[Serial monitor]
    SPIFFS[(SPIFFS\nHTML / CSS / JS)] --> ESP
```

The BME280 is the source of the two browser gauge values. The separate Si4463 path parses received radio packets. The current implementation calls its SSE update in the radio interrupt-processing path; **without received packets the gauges will obtain their initial values via `/readings`, but periodic live refresh is not guaranteed**.

## Hardware connections

### BME280 ↔ ESP32

The firmware comment specifies the standard ESP32 I²C pins:

| BME280 breakout pin | ESP32 | Notes |
| --- | --- | --- |
| VCC / VIN | 3.3 V, subject to breakout specification | Check whether your breakout provides a voltage regulator |
| GND | GND | Shared reference |
| SDA | GPIO21 | I²C data |
| SCL | GPIO22 | I²C clock |

`initBME()` calls `bme.begin(0x76)`. Some BME280 boards are configured at `0x77` instead; check the address and change the firmware if necessary. **Do not connect a bare 3.3 V sensor directly to 5 V logic.**

### Si4463 receiver

The project includes the local `lib/RF4463/` library and accesses a Si4463-class radio over SPI. Its receive functions explicitly toggle **GPIO5** as chip select, but the complete board-to-radio pinout is not documented in the repository. **Do not copy a guessed wiring table**: verify SPI SCK/MISO/MOSI, chip select, interrupt, shutdown, reset, voltage levels and 868 MHz configuration against your actual receiver board and the supplied library before connecting or transmitting.

## Getting started

1. Install **Visual Studio Code** and the **PlatformIO IDE** extension.
2. Clone or download this repository and open the folder containing the top-level `platformio.ini`.
3. Connect the BME280 to the ESP32 using the wiring above. The firmware also initialises an Si4463 receiver; if you only want the BME280 dashboard, you will need to remove or conditionally disable the `RF4463` setup and receive code before building/running without radio hardware.
4. In `platformio.ini`, change `upload_port = com5` to your actual Windows COM port or remove that line to let PlatformIO select the port.
5. Build and upload the firmware; **then upload the SPIFFS web assets** from `data/`.
6. Open the **serial monitor at 115200 baud** to inspect the network address and any sensor/radio diagnostic messages.

```sh
# Run these from the repository root
pio run -e esp32dev
pio run -e esp32dev -t upload
pio run -e esp32dev -t uploadfs
pio device monitor -b 115200
```

The original `platformio.ini` uses `board = esp32dev`, Arduino framework and `ESP Async WebServer`, Arduino_JSON, Adafruit BME280 and Adafruit Unified Sensor. The repository contains its own `RF4463` code. Library compatibility may require updating PlatformIO dependencies if you are using a newer ESP32 Arduino core.

### Connect to the dashboard

By default, `#define APMODE true` starts an access point with these values from `src/main.cpp`:

| Setting | Value |
| --- | --- |
| Wi-Fi network (SSID) | `EnvMon` |
| Access point password | `12345678` |
| Dashboard address | `http://192.168.1.1/` |

Connect your phone or computer to that Wi-Fi network and visit the address in a browser. **Change the default password before using the board outside a controlled demonstration.** The dashboard is served over plain HTTP without authentication or encryption.

To use station mode instead, change `APMODE` to `false`, enter your local SSID/password in `src/main.cpp`, re-upload the firmware and use the IP address printed to the serial monitor. Keep Wi-Fi credentials out of public Git commits.

## Dashboard and API

The web interface in `data/index.html` contains two Canvas gauges:

- **Temperature:** linear gauge from 0 to 40 °C, with a visual highlight above 30 °C.
- **Humidity:** radial gauge from 0 to 100 %RH, with a highlight from 80–100 %RH.

The backend returns JSON through `GET /readings`, for example:

```json
{
  "temperature": "22.5",
  "humidity": "48.3"
}
```

These values are strings in the current code. `data/script.js` converts/uses them when assigning gauge values. The client initially requests `/readings` and also subscribes to the `/events` EventSource stream (`new_readings` events). Update `data/script.js` to adjust colours, scales, gauge types and visual alerts.

### SPIFFS assets

| File | Purpose |
| --- | --- |
| `data/index.html` | Two-gauge dashboard markup |
| `data/script.js` | Gauge configuration, JSON parsing and SSE updates |
| `data/style.css` | Dashboard layout and styling |
| `data/gauge.min.js` | Browser Canvas gauge library |
| `data/Font_Awsome.css` | Icon stylesheet supplied with project |
| `data/favicon.png` | Browser tab icon |

**If the ESP32 connects to Wi-Fi but the web page is blank or returns missing files, upload the filesystem using `pio run -t uploadfs`.**

## Radio and packet decoder notes

The radio implementation uses a custom RF4463 library and includes Si4463 configuration headers, including an 868.3 MHz configuration variant. The decoder expects **18-byte receive packets** and checks a 16-bit digest with generator `0x8810` and initial key `0x5412`. Packet fields include device ID, device type, battery status and channel. Weather station packet types can be decoded into wind speed/direction, temperature, humidity, UV and rainfall depending on packet subtype.

This is an experimental receiver: the README is not a guarantee of interoperability with any particular commercial weather station. Confirm frequency plan, antenna and regulatory constraints for your region and equipment.

## Repository layout

```text
BME-CanvasGuages/
├── src/
│   └── main.cpp             # ESP32, BME280, Wi-Fi, HTTP/SSE, Si4463 decoding
├── data/
│   ├── index.html           # Web dashboard
│   ├── script.js            # Canvas gauge setup and updates
│   ├── style.css            # Web styles
│   ├── gauge.min.js         # Gauge rendering library
│   ├── Font_Awsome.css      # Icon stylesheet
│   └── favicon.png
├── lib/
│   └── RF4463/              # Local Si4463 driver and radio configurations
├── include/
├── test/
├── platformio.ini          # PlatformIO configuration
└── README.md
```

## Troubleshooting and engineering limitations

| Symptom | What to check |
| --- | --- |
| `Could not find a valid BME280 sensor` | Supply, SDA/SCL wiring, common ground, I²C address `0x76` vs `0x77` |
| Web page missing/blank | Upload files from `data/` using `pio run -t uploadfs`; check SPIFFS mount output |
| Browser cannot reach `192.168.1.1` | Connect to the `EnvMon` AP, disable phone automatic mobile-data fallback if needed |
| Gauges display once but don't update | SSE is emitted in the Si4463 receive path, not on a periodic BME280 timer; consider a timed SSE publisher |
| Firmware stops after sensor detection | Current `initBME()` enters an infinite loop on failure |
| Si4463 does not initialise | Verify external receiver hardware and pins; disable radio code for sensor-only use |
| Build fails on async webserver or ESP32 core | Check installed versions; the original project has unpinned `ESP Async WebServer` dependency |
| Temperature gauge goes off-scale | Its current range is 0–40 °C; adapt `data/script.js` for negative/outdoor temperatures |

### Suggested improvements

1. Separate the BME280 dashboard and Si4463 radio receiver behind compile-time flags so the dashboard runs without a radio board.
2. Send BME280 SSE readings on a fixed timer, independent of radio reception.
3. Display pressure (already available from the BME280) and optionally weather-station packet values.
4. Move SSIDs/passwords into a gitignored `secrets.h` or another local configuration file.
5. Document the actual Si4463 hardware, SPI pin mapping and receiver schematic.
6. Add an actual screenshot to `docs/images/` and embed it at the top of this README.

## Acknowledgements and project origin

This project is an extended adaptation of the ESP32 web-server gauges tutorial by Rui Santos and Random Nerd Tutorials (Rui and Sara Santos).

Original tutorial: https://randomnerdtutorials.com/esp32-web-server-gauges/

The original web-server architecture, BME280 interface, HTML/CSS and JavaScript gauges are retained or adapted. Additional functionality in this repository includes Wi-Fi access-point operation, locally hosted dashboard assets, Si4463 reception, packet-integrity checking, weather-station decoding and radio-triggered dashboard updates. These additions do not establish exclusive authorship of underlying libraries or decoding algorithms.

This is an independent adaptation, not an official Random Nerd Tutorials project. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for licence information and unresolved provenance checks. No blanket licence is asserted.

## Disclaimer

Educational/engineering demonstration, not a production-qualified environmental monitor or radio product. Validate sensor accuracy, radio connectivity, packet integrity, EMC and electrical safety for your specific hardware and application.
