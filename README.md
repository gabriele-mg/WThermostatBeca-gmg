# WThermostatBeca — GMG Fork

Local open-source firmware replacing Tuya's cloud module software on **ESP8266-based Beca, Moes, and Qiumi Wi-Fi thermostats** (`BHT-002`, `BHT-3000`, `BHT-6000`, `BAC-002` / `BAC-1000`). Control your thermostat from any browser on your LAN or integrate it with **Home Assistant** and **MQTT** — zero cloud dependencies, while the thermostat's MCU continues running its display, sensors, relay safety, and stored schedules.

**Latest release: [`2026.12.3-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/latest)** · [Web UI](#local-web-interface) · [Hardware](#hardware-compatibility) · [Upgrade & Downgrade](#upgrading--downgrading) · [Home Assistant](#home-assistant-integration) · [Changelog](Changes.md#version-2026123-gmg-2026-12-11) · [Beta Channel](BETA.md)

[![Release](https://img.shields.io/github/v/release/gabriele-mg/WThermostatBeca-gmg?label=release)](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/latest)
[![Beta Channel](https://img.shields.io/badge/beta%20channel-BETA.md-f59e0b)](BETA.md)
[![Build](https://github.com/gabriele-mg/WThermostatBeca-gmg/actions/workflows/build.yml/badge.svg)](https://github.com/gabriele-mg/WThermostatBeca-gmg/actions)
[![Downloads](https://img.shields.io/github/downloads/gabriele-mg/WThermostatBeca-gmg/total)](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases)

> Based on the work of **Folke Ashberg** ([fashberg/WThermostatBeca](https://github.com/fashberg/WThermostatBeca)) and **Klaus Ahrenberg** ([klausahrenberg/WThermostatBeca](https://github.com/klausahrenberg/WThermostatBeca)), with Web UI design inspired by **WThermostatBeca-labo** ([labodj/WThermostatBeca-labo](https://github.com/labodj/WThermostatBeca-labo)).
>
> Looking for upcoming pre-release builds or beta testing notes? See **[BETA.md](BETA.md)** — this README always tracks the latest stable release only.

---

## Local Web Interface

Open `http://<device_name>.local` (via mDNS) or `http://<device_ip>/config` for a responsive **Dark / Light** control dashboard with a touch-friendly 270° temperature dial (`0.5°C` device step, or `0.1°C` / `1.0°C` per hardware), live `/api/state` polling, mode/preset/switch toggles, next schedule preview, and unified subpages across desktop and mobile.

<picture>
  <source media="(max-width: 640px)" srcset="docs/images/Setup_Main_Mobile.png">
  <img src="docs/images/Setup_Main.png" width="760" alt="WThermostatBeca GMG dashboard on desktop dark theme">
</picture>

<details>
<summary>Light theme, Tools drawer, Weekly Schedules &amp; Configuration screens</summary>

#### Light Theme &amp; Tools Drawer

<p>
  <img src="docs/images/Setup_Main_Light.png" width="420" alt="Home dashboard in light theme">
  <img src="docs/images/Setup_Main_Tools.png" width="420" alt="Home dashboard with Settings & Tools expanded">
</p>

#### Weekly Schedule Editor (`/thermostat_schedules`)

Day tabs (`Workdays 1–5`, `Saturday`, `Sunday`), a color-coded 24-hour thermal timeline, quick day-copy buttons, `Undo` / `Discard`, and client + server chronological validation with rollback protection.

<picture>
  <source media="(max-width: 640px)" srcset="docs/images/Setup_Schedules_Mobile.png">
  <img src="docs/images/Setup_Schedules.png" width="760" alt="Weekly schedule editor with 24h timeline">
</picture>

#### Settings, Live WebLog, Diagnostics, OTA &amp; Minimal Images

| Screen | Preview |
| :--- | :--- |
| **Network, Static IP, MQTT &amp; mDNS** (`/wifi`) | <img src="docs/images/Setup_Network.png" width="520" alt="Network & MQTT settings"> |
| **Thermostat Settings** (`/thermostat`) | <img src="docs/images/Setup_Thermostat.png" width="520" alt="Thermostat settings"> |
| **Clock &amp; DST Rules** (`/clock`) | <img src="docs/images/Setup_Clock.png" width="520" alt="Clock settings"> |
| **Logging Levels** (`/logging`) | <img src="docs/images/Setup_Logging.png" width="520" alt="Logging settings"> |
| **Live WebSocket WebLog** (`/logging_weblog`) | <img src="docs/images/weblog.png" width="560" alt="Live WebSocket console"> |
| **Device Info** (`/info`) | <img src="docs/images/Setup_Info.png" width="520" alt="Device diagnostics page"> |
| **Firmware OTA** (`/firmware`) | <img src="docs/images/Setup_Firmware.png" width="520" alt="OTA firmware updater"> |
| **Minimal Interim Menu &amp; OTA** (`-minimal`) | <img src="docs/images/Setup_Minimal_Main.png" width="260" alt="Minimal menu"> <img src="docs/images/Setup_Minimal_Firmware.png" width="260" alt="Minimal OTA"> |

</details>

---

## What GMG Improves

| When you... | What the GMG fork improves over `1.22-fas` |
| :--- | :--- |
| **Open the device in a browser** | Modern Dark/Light dashboard at `/config` with live 270° rotary dial, instant `/api/control`, configurable mDNS (`<device_name>.local`, enabled by default with optional custom hostname and reset to default on `/wifi`), tabbed 24h timeline schedule editor with validation/rollback, WebLog pause/copy/status bar, confirmation before MCU reinit, extra diagnostics on `/info`, and fixed `GET /things/thermostat/schedules`. |
| **Use Home Assistant 2024–2026** | Rebuilt MQTT Discovery (`def_ent_id`, `"name": null`, `temp_unit: "C"`, numeric `min_temp`/`max_temp`/`temp_step`, LWT availability on all entities, `Child Lock` &amp; `Switch Back to Auto` config switches, clean retained cleanup on unused sensors, and on-demand MQTT/HTTP re-discovery). |
| **Change target temp, modes, or schedules** | Preserves `schedulesMode` on `BHT-002` `mode="off"`, cleanly switches `AUTO → MANUAL` when `targetTemperature` changes, fixes Sunday `00:30` rollover underflow and `BAC-002`/`BHT-002` relay state calculation, and keeps EEPROM persistence for `switchBackToAuto` &amp; `logLevelWeb`. |
| **Communicate with the Tuya MCU** | Bounds-checked `1024`-byte UART frame parser (`0x55 0x55 0xAA` resync, `250 ms` frame timeout, checksum recovery), `internalStateUpdate` anti-echo suppression, `mcuInitialize()` retry timers, leap-year &amp; timezone `parseTimeZone` fixes, and faster `5 ms` main loop. |
| **Upgrade or downgrade OTA (1 MB flash)** | Compressed `.bin.gz` fits directly over `1.22-fas`, while `wthermostat-minimal` uses an isolated EEPROM flag (`0xFE`) with forced SoftAP anti-brick fallback for safe two-step upgrades and downgrades. |

### Full Feature List
* **100% Local**: Wi-Fi Captive Portal initial setup (`WThermostat-<chipId>` / `12345678`), DHCP or Static IP, SoftAP fallback when Wi-Fi is unreachable or triggered via thermostat panel buttons, configurable mDNS (`<device_name>.local`, enabled by default with optional custom hostname in `/wifi`), and WebThings support (`/things/thermostat`).
* **Clock &amp; LCD Workaround**: NTP sync, custom timezone &amp; DST rules, and 1-second LCD clock drift workaround.
* **HVAC Profiles**:
  * **Heating (`BHT-002` / `BHT-3000` / `BHT-6000`)**: `off` / `auto` / `heat`, `eco` preset (`20°C`), optional external floor temperature probe (`floorTemperature`), and deadband Relay State Calculation without hardware mods.
  * **Fan Coil / A/C (`BAC-002-ALW` / `BAC-1000-ALW`)**: `heat` / `cool` / `fan_only` / `off`, `fanMode` (`auto` / `low` / `medium` / `high`), `preset` (`none` / `away` / `scheduler`).
* **Automation &amp; Diagnostics**: `Switch Back to Auto` at next schedule period, weekly schedules (`w`/`a`/`u` × `P1–P6`) over Web UI, HTTP, or MQTT, Wi-Fi RSSI &amp; IP sensors, MQTT telemetry logging, and live WebSocket WebLog.

---

## Hardware Compatibility

Only **ESP8266 Wi-Fi models** (with `-W` suffix, e.g. `-GBLW`, `-GALW`) using Tuya MCU protocol are supported; ZigBee (`-GALZBW`) or offline thermostats lack an ESP8266 Wi-Fi module. See [Installation.md](Installation.md) for wiring and mounting.

| Model Family | Capabilities | Notes |
| :--- | :--- | :--- |
| **`BHT-002`**, **`BHT-3000` / `BTH-3000L`**, **`BHT-6000`** (`GA`, `GB`, `GC`) | Heating + Weekly Schedule | Optional external Floor Sensor (`GB` or hardware-equipped units). |
| **`BAC-002-ALW`**, **`BAC-1000-ALW`** | Heating, Cooling, Fan (`auto`/`low`/`med`/`high`), Schedule | Requires switching profile to `BAC-002-ALW` in Thermostat Config. |

<details>
<summary>Relay variants (GA / GB / GC) &amp; Two-Controller architecture</summary>

* **GA (Water heating, 3 A)**: Two relays for opening/closing valve (Pin 1–3 close, Pin 2–3 open).
* **GB (Electric floor heating, 16 A)**: Direct load relay on Pin 1–2; typically includes external floor probe.
* **GC (Water/Gas boiler, 3 A)**: Potential-free dry contact relay on Pin 1–2.

Internally these thermostats contain two chips: a **Sonix `SN8F57083` MCU** running proprietary code for buttons, display, temperature sampling, and relay safety, and a **Tuya `ESP8266` module** running **WThermostatBeca** that communicates with the MCU at `9600 baud` (`0x55 0xAA`). Because the MCU controls the physical relays and screen, hardware limits (like `0.5°C` step or fixed `20°C` Eco temp) are enforced by the MCU itself.

![Dual-controller hardware architecture](docs/images/how-it-works.png)

</details>

---

## Quick Start &amp; First Setup

1. **Flash or install firmware**: On devices still running stock Tuya firmware, check [Flashing.md](Flashing.md) (serial flash or Tasmota/OpenSource OTA; recent Tuya stock modules usually require serial flashing). Once WThermostat is installed, download firmware from [Releases](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases).
2. **Connect to setup AP**: Join Wi-Fi **`WThermostat-<chipId>`** (password **`12345678`**) and open `http://192.168.4.1` (or wait for Captive Portal). Enter your 2.4 GHz Wi-Fi (and optional Static IP / MQTT settings), then save &amp; reboot.
3. **Configure model &amp; clock**: Open `http://<device_ip>/config` → **Settings &amp; Device Tools** → select your **Thermostat Model**, **Temperature Precision** (`0.5` default for most devices), and **Clock &amp; DST** rules. See [Configuration.md](Configuration.md).

---

## Upgrading &amp; Downgrading

Both `.bin` and compressed `.bin.gz` images can be uploaded directly in `/firmware` (including from `1.22-fas`). Always verify checksums against `SHA256SUMS.txt` from the release assets and **Reboot** beforehand to maximize free heap.

| Upgrade / Downgrade Path | Method | EEPROM / Settings Behavior |
| :--- | :--- | :--- |
| **`1.22-fas` → GMG Fork** | Direct `.bin.gz` OTA (or 2-step via `-minimal` without saving `/wifi`) | **All settings preserved** (`0x64/0xF1` → `0x66/0xF1` auto-migrated) |
| **`1.22-fas` → `-minimal` → `1.22-fas`** | Abort during 2-step upgrade (without saving `/wifi` in `-minimal`) | **100% original settings preserved** (`0x64/0xF1` untouched) |
| **`1.23.beta1-fas` ↔ GMG Fork** | Direct `.bin.gz` or via `-minimal` (without saving `/wifi`) | **All settings preserved** (`0x66/0xF1` compatible) |
| **GMG Fork → `1.22-fas`** | Required 2-step via `wthermostat-minimal-*.bin.gz` | **Clean EEPROM reset** (`1.22-fas` boots SoftAP `WThermostat-<chipId>` / `12345678`) |
| **Klaus Ahrenberg → GMG Fork** | Direct `.bin.gz` or 2-step via `-minimal` | Wi-Fi kept; thermostat parameters reset to defaults |

### Current OTA Images (`2026.12.3-gmg`)
* **`wthermostat-2026.12.3-gmg.bin.gz`**: `341,817 B` (~334 KiB) / `.bin`: `482,064 B` (Flash `46.7%`, RAM `42.2%`) — supports direct `.bin.gz` OTA from `1.22-fas` and earlier `2026.12.x-gmg` builds ([Changelog](Changes.md#version-2026123-gmg-2026-12-11)).
* **`wthermostat-minimal-2026.12.3-gmg.bin.gz`**: `254,599 B` (~249 KiB) / `.bin`: `356,672 B` (Flash `34.4%`, RAM `38.2%`) — use for 2-step upgrades if heap is tight, and **always** use as the interim step when downgrading.

<details>
<summary>Step-by-step downgrade procedure (back to 1.22-fas or 1.23.beta1-fas)</summary>

1. Download **`wthermostat-minimal-2026.12.3-gmg.bin.gz`** from this fork's [Releases](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases) and the target firmware from [fashberg/WThermostatBeca/releases](https://github.com/fashberg/WThermostatBeca/releases).
2. Reboot the device, open `http://<device_ip>/firmware`, upload **`wthermostat-minimal-2026.12.3-gmg.bin.gz`**, and wait ~20s.
3. Reopen `http://<device_ip>/firmware` (if Wi-Fi fails, `-minimal` activates SoftAP fallback `WThermostat-<chipId>` / `12345678` at `http://192.168.4.1/firmware`). Do **not** save `/wifi` if returning to `1.23.beta1-fas` and wanting settings preserved.
4. Upload **`wthermostat-1.22-fas.bin.gz`** (or `1.23.beta1-fas.bin.gz`). On `1.22-fas`, EEPROM resets safely to defaults and starts SoftAP `WThermostat-<chipId>` for clean reconfiguration.

</details>

---

## Home Assistant Integration

1. Enable **MQTT** and **Support Autodiscovery for Home Assistant using MQTT** under **Network** (`/wifi`), using a **persistent MQTT broker** (e.g., Mosquitto with `persistence true`) so retained discovery payloads survive restarts.
2. WThermostat automatically registers up to **7 entities** compatible with **Home Assistant 2024–2026**:
   * `climate.<slug>` (`BHT-002`: `heat` / `auto` / `off` + `away`; `BAC-002`: `heat` / `cool` / `fan_only` / `off` + `fan_modes` + `away` / `scheduler`)
   * `sensor.<slug>_temperature` (`temperature`, `measurement`)
   * `sensor.<slug>_floor_temperature` (published when Floor Sensor is enabled on `BHT-002`; cleared otherwise)
   * `sensor.<slug>_wifi_rssi` (`diagnostic`, `dBm`) &amp; `sensor.<slug>_ip` (`diagnostic`)
   * `switch.<slug>_child_lock` (`config`, `locked`) &amp; `switch.<slug>_switch_back_to_auto` (`config`, `switchBackToAuto`)
3. Need to force re-discovery without rebooting? Click **Push HA Discovery** in the Web UI Tools drawer or publish an empty message to `<your_topic>/cmnd/things/thermostat/hassdiscovery`.

> *(Temporary placeholders below — will be replaced by live Home Assistant screenshots from physical hardware tests.)*

<p>
  <img src="docs/images/homeassistant.png" width="260" alt="Home Assistant climate card placeholder">
  <img src="docs/images/hass_detail.png" width="260" alt="Home Assistant detail card placeholder">
  <img src="docs/images/hass_discovery.png" width="260" alt="Home Assistant discovery placeholder">
</p>

<details>
<summary>Manual MQTT climate YAML examples (if not using Autodiscovery)</summary>

**Heating (`BHT-002`):**

```yaml
mqtt:
  climate:
    - name: Room Thermostat
      availability_topic: "home/room/tele/LWT"
      payload_available: "Online"
      payload_not_available: "Offline"
      action_topic: "home/room/stat/things/thermostat/properties"
      action_template: "{{value_json.action}}"
      temperature_command_topic: "home/room/cmnd/things/thermostat/properties/targetTemperature"
      temperature_state_topic: "home/room/stat/things/thermostat/properties"
      temperature_state_template: "{{value_json.targetTemperature}}"
      current_temperature_topic: "home/room/stat/things/thermostat/properties"
      current_temperature_template: "{{value_json.temperature}}"
      mode_command_topic: "home/room/cmnd/things/thermostat/properties/mode"
      mode_state_topic: "home/room/stat/things/thermostat/properties"
      mode_state_template: "{{value_json.mode}}"
      modes: ["heat", "auto", "off"]
      preset_mode_command_topic: "home/room/cmnd/things/thermostat/properties/preset"
      preset_mode_state_topic: "home/room/stat/things/thermostat/properties"
      preset_mode_value_template: "{{value_json.preset}}"
      preset_modes: ["away"]
      min_temp: 5
      max_temp: 35
      temp_step: 0.5
```

**Air Conditioning (`BAC-002-ALW`):**

```yaml
mqtt:
  climate:
    - name: Bedroom AC Control
      availability_topic: "home/bedroom/tele/LWT"
      payload_available: "Online"
      payload_not_available: "Offline"
      action_topic: "home/bedroom/stat/things/thermostat/properties"
      action_template: "{{value_json.action}}"
      temperature_command_topic: "home/bedroom/cmnd/things/thermostat/properties/targetTemperature"
      temperature_state_topic: "home/bedroom/stat/things/thermostat/properties"
      temperature_state_template: "{{value_json.targetTemperature}}"
      current_temperature_topic: "home/bedroom/stat/things/thermostat/properties"
      current_temperature_template: "{{value_json.temperature}}"
      mode_command_topic: "home/bedroom/cmnd/things/thermostat/properties/mode"
      mode_state_topic: "home/bedroom/stat/things/thermostat/properties"
      mode_state_template: "{{value_json.mode}}"
      fan_mode_command_topic: "home/bedroom/cmnd/things/thermostat/properties/fanMode"
      fan_mode_state_topic: "home/bedroom/stat/things/thermostat/properties"
      fan_mode_state_template: "{{'None' if value_json.fanMode in ('','none') else value_json.fanMode}}"
      fan_modes: ["auto", "low", "medium", "high"]
      modes: ["heat", "cool", "fan_only", "off"]
      preset_mode_command_topic: "home/bedroom/cmnd/things/thermostat/properties/preset"
      preset_mode_state_topic: "home/bedroom/stat/things/thermostat/properties"
      preset_mode_value_template: "{{value_json.preset}}"
      preset_modes: ["away", "scheduler"]
      min_temp: 10
      max_temp: 35
      temp_step: 0.5
```

</details>

---

## HTTP &amp; MQTT API

<details>
<summary>HTTP REST endpoints, MQTT topics, and command examples</summary>

### HTTP Endpoints (LAN)

| Endpoint | Method | Purpose |
| :--- | :--- | :--- |
| `/config` | `GET` | Serves the HTML Web UI (or JSON state if `Accept: application/json`) |
| `/api/state` | `GET` | Current thermostat, Wi-Fi/mDNS/MQTT, schedule preview, and capability JSON |
| `/api/control` | `POST` | Form-encoded control (`power`, `targetTemperature`, `mode`, `preset`, `fanMode`, `ecoMode`, `locked`, `switchBackToAuto`) returning updated JSON |
| `/api/hassdiscovery` | `POST` | Form param `remove=0` (publish) or `remove=1` (remove) Home Assistant MQTT discovery |
| `/api/mdns` | `GET` | Current mDNS status, default/custom hostname, and active `.local` address |
| `/things/thermostat/properties` | `GET` / `PUT` | WebThings properties JSON |
| `/things/thermostat/schedules` | `GET` / `PUT` | Weekly schedule JSON (`w1h`–`w6t`, `a1h`–`a6t`, `u1h`–`u6t`) |

```sh
# Read live state JSON
curl -s http://<device_ip>/api/state

# Set target temperature & lock physical keypad
curl -s -X POST -d "targetTemperature=21.5&locked=1" http://<device_ip>/api/control

# Trigger Home Assistant discovery refresh
curl -s -X POST -d "remove=0" http://<device_ip>/api/hassdiscovery
```

### MQTT Topics (`<base>` = configured topic, e.g. `home/livingroom`)

| Topic under `<base>` | Direction | Description |
| :--- | :--- | :--- |
| `stat/things/thermostat/properties` | Publish (retain) | Complete JSON state on change or every 5 min |
| `cmnd/things/thermostat/properties` | Subscribe | Empty payload requests state; JSON object sets properties |
| `cmnd/things/thermostat/properties/<prop>` | Subscribe | Empty payload reads `<prop>`; payload sets single property (`targetTemperature`, `mode`, `preset`, `fanMode`, `ecoMode`, `locked`, `switchBackToAuto`, `deviceOn`, `schedulesMode`) |
| `stat/things/thermostat/schedules` / `cmnd/.../schedules` | Pub / Sub | Read or update `w`/`a`/`u` schedule entries |
| `cmnd/things/thermostat/hassdiscovery` | Subscribe | Re-publish Home Assistant discovery immediately |
| `cmnd/things/thermostat/mcucommand` | Subscribe | Raw Tuya hex frame TX to MCU |
| `cmnd/things/logging/properties/logLevel` | Subscribe | Set runtime log level (`silent\|fatal\|error\|warning\|notice\|trace\|verbose`) |
| `tele/LWT`, `tele/log` | Publish | `Online`/`Offline` availability and MQTT telemetry logs |

```sh
# Set target temperature and heat mode
mosquitto_pub -h mqtt -t "home/room/cmnd/things/thermostat/properties" -m '{"targetTemperature":22.0,"mode":"heat"}'

# Toggle Switch Back to Auto (persists in EEPROM)
mosquitto_pub -h mqtt -t "home/room/cmnd/things/thermostat/properties/switchBackToAuto" -m "true"

# Trigger Home Assistant discovery immediately
mosquitto_pub -h mqtt -t "home/room/cmnd/things/thermostat/hassdiscovery" -n
```

</details>

---

## Build from Source

<details>
<summary>PlatformIO CLI instructions (no Node.js required)</summary>

Frontend assets in [`ui/`](ui) are minified and gzipped into C `PROGMEM` arrays (`web_assets_gz.h`) automatically at build time by [`pio/web_assets.py`](pio/web_assets.py) using standard Python 3 — no Node.js/npm toolchain needed.

```sh
git clone https://github.com/gabriele-mg/WThermostatBeca-gmg.git
cd WThermostatBeca-gmg

# Production full firmware (.bin in build_output/firmware/)
pio run -e wthermostat

# Minimal OTA / recovery firmware (MQTT & Thermostat UI excluded)
pio run -e wthermostat-minimal

# Development build with UART debug logs (do NOT flash onto thermostat hardware!)
pio run -e wthermostat-debug
```

Compress for OTA with `gzip -9 -k build_output/firmware/wthermostat-*.bin`. Automated builds run on every push and release tag via [`.github/workflows/build.yml`](.github/workflows/build.yml).

</details>

---

## Reporting Issues

When opening an issue on [GitHub Issues](https://github.com/gabriele-mg/WThermostatBeca-gmg/issues), please include:
* Firmware version (`2026.12.3-gmg` or earlier), thermostat hardware model (e.g. `BHT-002-GBLW`), and MCU ID from `/info`.
* Logs from `/logging_weblog` or MQTT (`tele/log`) — remember to remove Wi-Fi/MQTT credentials before posting.
