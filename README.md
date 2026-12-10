# ESP8266 Oil Tank Monitor (Witty Cloud)

Optical fill-level measurement for translucent heating-oil tanks. A WS2812B strip runs along the
tank wall. The firmware lights **one LED at a time** and reads the Witty Cloud's onboard LDR (`A0`).
Oil absorbs the light, so the LDR sees little. Air lets light through the wall, so the LDR sees a
clear spike. The first sustained jump (3 consecutive LEDs above `ambient + threshold`) is the
oil/air boundary.

`height_cm = led_index / 144 * 100`
`single_tank_liters = clamp(a·h² + b·h + c, 0, max)` (default `-0.04·h² + 47.8·h - 170`)
`total_liters = single × tank count`

## Hardware

| Part | Notes |
|---|---|
| Witty Cloud (ESP8266) | Onboard LDR on `A0` |
| WS2812B strip, 144 LED/m, 1.5 m (216 LEDs) | Index 0 = bottom of the tank |

Wiring:

- Strip `DIN` to **GPIO5 (D1)** (default, changeable in the UI)
- Strip `GND` to board `GND`
- Strip `5V` to board `VIN`/5V (USB)
- Optional: 330 Ω in series with DIN, and a 1000 µF capacitor across 5V/GND

**Onboard pins to avoid:** GPIO12, GPIO13, GPIO15 = RGB LED, GPIO4 = button, GPIO0/GPIO2 = boot strapping
(GPIO15 must be low at boot). The UI warns when one of these is selected.

**Power:** only one LED is lit at a time during a scan, so the current stays within the USB budget.
Strip LEDs are off at all other times.

**Optics:** mount the strip and LDR so the LDR sees the light of the active LED through the tank
wall. Shield it from room light. The ambient baseline is measured with all LEDs off before each
scan. Use the live scan chart to tune the threshold.

## Build & flash

Requires [PlatformIO](https://platformio.org/).

```bash
pio run -t upload        # firmware
pio run -t uploadfs      # web UI (data/ -> LittleFS)
pio device monitor
```

Upload the filesystem at least once and after any change in `data/`. Uploading the filesystem
erases `config.json` and the history stored on LittleFS.

## First setup

1. On first boot (or with no Wi-Fi saved) the device opens the AP **`OilTankMonitor-Setup`** (open, no
   password). Connect and browse to `http://192.168.4.1/`.
2. **Configuration** tab: enter SSID/password 1 (and optionally 2), then Save.
3. The device joins the first available network (primary, then backup). If neither connects within
   15 s each, the AP is re-enabled and the device retries STA every 5 minutes, so it is never locked out.
4. Open `http://<hostname>.local/` (default `oiltank`) or the IP shown in your router.
5. Press **Run live scan** and check the chart. Adjust *LDR threshold* until the green line separates
   "oil" bars from "air" bars.

The AP has no password, so configure Wi-Fi quickly or put the device behind a trusted network.
Stored Wi-Fi/MQTT passwords are never returned by the API. Empty password fields keep the old value.

## Schedule & time

A scan runs daily at **03:00** local time (NTP, default TZ `CET-1CEST,M3.5.0,M10.5.0/3`). It needs
a synced clock. Manual scans work from the UI or MQTT.

## MQTT

- Broker: fixed `IP:Port`, or mDNS discovery of `_mqtt._tcp` (toggle in the UI)
- Publishes (retained) to the topic, default `heating/oil_tank/status`:

```json
{"height_cm":72.2,"single_tank_liters":1486.3,"total_liters":4458.9,"fill_percentage":74.3,
 "ambient_ldr":112,"threshold_ldr":150,"led_index":104,"timestamp":1760238000}
```

- Trigger a scan: publish `scan` to `<topic>/cmd` (e.g. `heating/oil_tank/status/cmd`)

## History storage

- `/daily.csv`: last 7 measurements (1W view)
- `/weekly.csv`: one entry per week, max 104 (about 2 years), append-only until full to limit flash wear
- Views `1W`, `1M`, `6M`, `1Y`, `2Y`. Chart.js is loaded from the CDN, with an inline SVG fallback when offline.

## HTTP API

`GET /api/status`, `GET /api/readings`, `POST /api/scan`, `GET /api/history?range=1W|1M|6M|1Y|2Y`,
`DELETE /api/history`, `GET|POST /api/config`

## Code layout

`src/`: `Config` (LittleFS JSON), `Scanner` (non-blocking scan, runtime re-creatable NeoPixel driver),
`History`, `WifiManager`, `MqttService`, `WebUi` + `WebConfigApi`, `main`. `data/`: `index.html`,
`style.css`, `app.js`.

## Notes / limitations

- Only the firmware build was verified (`pio run`). Hardware behaviour, thresholds and the volume
  formula need calibration on your tank.
- The web UI and the API are unauthenticated. Keep the device on a trusted network.
- The scan takes about `LED count × (settle time + ~5 ms)` (about 18 s with defaults).
