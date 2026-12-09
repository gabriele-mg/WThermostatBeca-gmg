# WThermostatBeca - GMG Fork

[![GitHub version](https://img.shields.io/github/release/gabriele-mg/WThermostatBeca.svg)](https://github.com/gabriele-mg/WThermostatBeca/releases/latest)
[![GitHub release (latest by date including pre-releases)](https://img.shields.io/github/v/release/gabriele-mg/WThermostatBeca?include_prereleases&label=beta)](https://github.com/gabriele-mg/WThermostatBeca/releases)
[![GitHub download](https://img.shields.io/github/downloads/gabriele-mg/WThermostatBeca/total.svg)](https://github.com/gabriele-mg/WThermostatBeca/releases/latest)
[![Gitpod ready-to-code](https://img.shields.io/badge/Gitpod-ready--to--code-blue?logo=gitpod)](https://gitpod.io/#https://github.com/gabriele-mg/WThermostatBeca)
[![GitHub Actions](https://img.shields.io/github/actions/workflow/status/gabriele-mg/WThermostatBeca/build.yml?branch=master)](https://github.com/gabriele-mg/WThermostatBeca/actions)

Based on the work of **Folke Ashberg** (<https://github.com/fashberg/WThermostatBeca>) and **Klaus Ahrenberg** (<https://github.com/klausahrenberg/WThermostatBeca>).

Current firmware version: **`2026.12.0-gmg`** (CalVer + `-gmg` fork suffix — see [Changes.md](Changes.md) for the full changelog).

Replaces original Tuya firmware on Beca/Moes/Qiumi thermostat with ESP8266 WiFi module.

## Supported Devices

The firmware has been tested or reported to work with following devices:

* BHT-002 WiFi Thermostat
  * BHT-002-GALW (Water/Gas heating)
  * BHT-002-GBLW (Electrical floor heating)
  * BHT-002-GCLW (Water/Gas Boiler)
* BHT-6000 WiFi Thermostat
  * BHT-6000-GALW, BHT-6000-GBLW, BHT-6000-GCLW
* BHT-3000 WiFi Thermostat
  * BHT-3000-GALW, BHT-3000-GBLW, BHT-3000-GCLW
  * also known as BTH-3000L-ABLW, BTH-3000L-GBLW, BTH-3000L-GCLW
* BAC-1000-ALW WiFi Thermostat for Conditioning (heating, cooling, ventilation)
  * also known as BAC-002-ALW

![homeassistant](docs/images/bac-002-wifi.jpg)

## Features

* No Cloud dependencies!
* Enables thermostat to communicate via MQTT and/or Mozilla WebThings
* Autodiscovery for WebThings via mDNS and for Home Assistant via MQTT
* Configuration of connection (DHCP or static IP), device parameters and schedules via web interface
* Captive Portal support for initial setup and cleartext password toggle on request
* Provides Fallback to Access Point mode if WiFi fails or if requested using panel-buttons
* Provides NTP, timezone handling, Daylight-Saving calculation and 1-sec LCD clock workaround
* Reading and setting of all parameters via MQTT
* Reading and setting of main parameters via WebThings
* Only BHT-002-GxLW: `actualFloorTemperature` (external temperature sensor)
* Only BAC-002-ALW: `fanSpeed` (`auto|low|medium|high`); `systemMode` (`cooling|heating|ventilation`)
* Reading and setting of time schedules via MQTT and Web-GUI
* Automatic switching back to temperature-scheduling from manual mode at next schedule interval (optional, configurable via Web-GUI or MQTT)
* RelayStateCalculation — shows current state of heating/cooling without soldering
* Eco-Mode fixed to 20°C
* Diagnostics & logging: full status/info page, WiFi RSSI and device IP sensors (Info-Page, MQTT, Home Assistant), MQTT logging, and live WebSocket WebLog
* Interim `-minimal` firmware for OTA upgrades/downgrades and PlatformIO direct OTA upload (`pio/espupload.py`)
* GitPod cloud development support
* **GMG Fork (`2026.12.0-gmg`) enhancements & fixes**
  * **Home Assistant 2024–2026 MQTT Autodiscovery**:
    * Updated discovery payloads using `def_ent_id` (replacing deprecated/removed `object_id`), `"name": null` on `climate`, distinct hardware `dev.mdl` (`BHT-002-GxLW` / `BAC-002-ALW`), numeric `min_temp` / `max_temp` / `temp_step` (`0.5` or `1.0` matching device step), explicit `temp_unit: "C"`, `fan_modes` + `None` normalization for `BAC-002-ALW`
    * Availability LWT (`~/tele/LWT`) added to all sensors and switches, plus `stat_cla: "measurement"` on temperature/RSSI sensors and `ent_cat: "diagnostic"` on RSSI/IP
    * Added two HA `config` switch entities (`Child Lock` for `locked` and `Switch Back to Auto` for `switchBackToAuto`, fixing EEPROM `becaBits1` persistence when toggled over MQTT/API)
    * Proper retained cleanup (`""`) for `_floorsensor` when disabled or on `BAC-002`, full 7-topic cleanup on `removeDiscovery`, and manual MQTT trigger `<your_topic>/cmnd/things/thermostat/hassdiscovery`
  * **Tuya MCU protocol, clock, logging & UI bugfixes**:
    * Hardened serial UART parser (1024-byte bounds checks, `0x55 0x55 0xAA` preamble resync, 250 ms inter-byte timeout, checksum resynchronization) and fixed-buffer validation on `commandHexStrToSerial()` and MCU Product ID
    * Eliminated MCU command echo/loopback via `internalStateUpdate` suppression, added timeout/retry (`3000 ms` / `1500 ms`) to `mcuInitialize()`, and preserved MCU manual setpoint pre-NTP in `AUTO` mode
    * Preserved 1-byte device protocol for `0.5°C` / `1.0°C` step on `DP 0x02`/`0x03`/`0x66` with `lround()` + `constrain(0, 255)` rounding guard on TX
    * Fixed `mode="off"` on `BHT-002` (preserves `schedulesMode`), switching from `AUTO` to `MANUAL` on `targetTemperature` change, `BAC-002`/`BHT-002` relay simulation & initial `state`/`action`, Sunday `00:30` schedule rollover underflow, and `schedules[54]` signed bounds checks
    * Fixed `WClock` leap-year calculation (`BreakTime`), `parseTimeZone` memory leak/null safety and `lastRun` throttling; fixed `WLogDevice` `logLevelWebByte` persistence and distinct `logLevelWeb` property ID; fixed `/thermostat` config page `deadzoneTemp` value and `GPIO 4` label; distinguished `MCU_NETWORKMODE_CONNECTED` vs `CONNECTEDCLOUD`
  * **Reliable OTA & `wthermostat-minimal` improvements**:
    * Isolated `FLAG_OPTIONS_APPLICATION = 0xFE` for `-DMINIMAL` so saving `/wifi` during interim/downgrade boots cannot corrupt application EEPROM offsets on subsequent full flashes
    * Updated `settingsNeedsUpdate()` check to avoid needless EEPROM rewrites on every reboot, freed `settingsOld` heap in `-minimal`, cleaned `platformio.ini` `lib_deps` for `wthermostat-minimal`, and verified 1 MB `.bin.gz` direct OTA + two-step upgrade & downgrade flows

## Hardware-Versions

You need the WiFi Version! (W in product name suffix, like -GAL**W**). There are also a versions without WLAN (Offline-Version and ZigBee-Version (-GALZBW)). See [Diagnose Can we add WiFi to Non-WiFi Thermostat bac-002.pdf](./docs/Diagnose%20Can%20we%20add%20WiFi%20to%20Non-WiFi%20Thermostat%20bac-002.pdf)

The BHT Version is for heating only. The BAC-Version has modes Cooling, Heating and Ventilation.
The BHT-002-GA/GB/GC versions only differs in relays-wiring.

### Difference between GA, GB and GC

* GA - Water-Heating
  * Two Relays for opening and closing valve
  * Only one Relay will be closed at the same time
  * Closing Relay PIN 1 - PIN 3 (N or L)
  * Opening Relay PIN 2 - PIN 3 (N or L)
  * Product Spec says Max Power: 3 A
* GB - Electric-Heating
  * Connect Heating between PIN 1 and PIN 2
  * Product Spec says Max Power: 16 A
* GC - Water/Gas Boiler
  * One Relay - potential free (dry contact)
  * Relay on PIN 1 - PIN 2 (dry contacts)
  * Product Spec says Max Power: 3 A

### Hardware Installation

Here a description of how to install the hardware - indepentdent from Open Source WThermostat.
**No special Hardware installation necessary for Upgrading to this firmware!**

* see [Installation.md](Installation.md)

## Download binaries

Pre-built binaries can be downloaded from the [releases page](https://github.com/gabriele-mg/WThermostatBeca/releases). See [Changes.md](Changes.md) for version history (historical upstream `fashberg` releases are archived at <https://github.com/fashberg/WThermostatBeca/releases>).

## Software Installation

:warning: **Nearly all devices are now shipped with a new Firmware which cannot be upgraded Over The Air with non-tuya-servers.**
 In this case you cannot longer use tuya-convert and you have to open the device for soldering or use a 3d-printed pogo-adapter.

You can install the firmware either

* by using tuya-convert - no Hardware Modifications necessary
* by soldering cables to the ESP-Modules using an ESP/Arduino-Programmer (3,3 Volt TTL)
* by using OTA Upgrade on tasmota or other Open Source ESP Firmware

Yoube video of converting to 1.14-fas with tuya-convert: <https://youtu.be/fqfghJqnK_8>

Follow instructions here: [Flashing.md](Flashing.md)

## Initial configuration

* The devices becomes an Access Point
* Connect to WiFi `WThermostat-<chipId>` with Password `12345678`
* Open `http://192.168.4.1` or wait for Captive Portal to be opened on Android
* Configure your WiFi Settings
* After initial setup, the device configuration is available at `http://<device_ip>/`
* Configure device model, clock and other settings

See [Configuration.md](Configuration.md) for a detailed explanation of the setup.

## Upgrading & Downgrading

You can upgrade directly from **`1.22-fas`** (or **`1.23.beta1-fas`**) to **`2026.12.0-gmg`** over the air via `/firmware` (accepting both `.bin` and compressed `.bin.gz` images), and you can always downgrade back via **`wthermostat-minimal-2026.12.0-gmg.bin.gz`**. Please verify your settings after every flash!

| Path | Recommended Method | Settings Behavior |
| :--- | :--- | :--- |
| **`1.22-fas` → `2026.12.0-gmg`** | Direct `.bin.gz` OTA (or 2-step via `-minimal` without saving `/wifi`) | **All settings preserved** (auto-migrates `0x64/0xF1` → `0x66/0xF1`) |
| **`1.22-fas` → `-minimal` → `1.22-fas`** | Abort during 2-step upgrade (without saving `/wifi` in `-minimal`) | **All original settings preserved** (`0x64/0xF1` untouched) |
| **`1.23.beta1-fas` ↔ `2026.12.0-gmg`** | Direct `.bin.gz` or via `-minimal` (without saving `/wifi`) | **All settings preserved** (`0x66/0xF1` compatible) |
| **`2026.12.0-gmg` → `1.22-fas`** | 2-step via `wthermostat-minimal-2026.12.0-gmg.bin.gz` | **Clean EEPROM reset** (`1.22-fas` starts SoftAP `WThermostat-<chipId>` / `12345678` at `http://192.168.4.1`) |
| **Klaus Ahrenberg → `2026.12.0-gmg`** | Direct `.bin.gz` or 2-step via `-minimal` | Wi-Fi settings preserved; thermostat settings reset to defaults |

### Upgrading from `1.22-fas` (or `1.23.beta1-fas`) to `2026.12.0-gmg`

* **Option A — Direct OTA (recommended)**:
  1. Open `http://<device_ip>/` and click **Reboot** to maximize free heap before uploading.
  2. Open `http://<device_ip>/firmware` and upload **`wthermostat-2026.12.0-gmg.bin.gz`** (`313 KB` — natively supported by `1.22-fas`, leaving `> 256 KB` free OTA margin on 1 MB flash).
  3. Wait ~15–30 seconds for the reboot. EEPROM migrates automatically (`0x64/0xF1` → `0x66/0xF1`), preserving Wi-Fi, MQTT, NTP/TZ, thermostat model, floor sensor, `switchBackToAuto`, deadzone, weekday offset and log levels.
* **Option B — Two-step OTA via `wthermostat-minimal` (if you get `"Not Enough Space"`)**:
  1. Reboot the device, open `http://<device_ip>/firmware`, and upload **`wthermostat-minimal-2026.12.0-gmg.bin.gz`** (`255 KB`).
  2. Wait for reboot, then open `http://<device_ip>/firmware` (**do NOT save `/wifi` while on `-minimal`** if you want `1.22-fas` application settings migrated intact; saving `/wifi` in `-minimal` sets flag `0x66/0xFE`, preserving network settings while starting application settings with clean defaults).
  3. Upload **`wthermostat-2026.12.0-gmg.bin.gz`**. *(Note: if you abort while still on `-minimal` without having saved `/wifi` and flash `wthermostat-1.22-fas.bin.gz` back, 100% of original `1.22-fas` settings remain intact.)*
* **From Klaus Ahrenberg's version**:
  * Only WLAN settings are kept; use `wthermostat-minimal-2026.12.0-gmg.bin.gz` as interim firmware if you encounter `"Not Enough Space"`.

### Downgrading Procedure (via `wthermostat-minimal`)

Because `wthermostat-2026.12.0-gmg.bin` (`450 KB`) uses more flash than `wthermostat-minimal`, always step through `wthermostat-minimal` when downgrading so you have `~659 KB` of free OTA space and built-in anti-brick AP protection:

1. **Download both binaries**:
   * **`wthermostat-minimal-2026.12.0-gmg.bin.gz`** from this fork's [Releases](https://github.com/gabriele-mg/WThermostatBeca/releases).
   * Your target firmware (e.g., **`wthermostat-1.22-fas.bin.gz`** or **`wthermostat-1.23.beta1-fas.bin.gz`**) from [fashberg/WThermostatBeca/releases](https://github.com/fashberg/WThermostatBeca/releases).
2. **Reboot first**: Open `http://<device_ip>/` and click **Reboot** to maximize free RAM.
3. **Flash `minimal`**: Open `http://<device_ip>/firmware`, select **`wthermostat-minimal-2026.12.0-gmg.bin.gz`**, upload it, and wait ~15–30 seconds for reboot into `2026.12.0-gmg-minimal`.
4. **Reconnect to `/firmware` (do NOT touch `/wifi`)**:
   * Reopen `http://<device_ip>/firmware`.
   * *Anti-brick SoftAP fallback*: `-minimal` forces AP fallback always enabled; if Wi-Fi fails after 10 attempts, connect to **`WThermostat-<chipId>`** (password **`12345678`**) and open **`http://192.168.4.1/firmware`**.
   * *Important*: Do **not** save `/wifi` in `-minimal` if you want `1.23.beta1-fas` settings preserved (saving `/wifi` in `-minimal` writes isolated flag `0x66/0xFE`, keeping network settings safe while resetting application settings cleanly).
5. **Flash target firmware**: Upload **`wthermostat-1.22-fas.bin.gz`** (or **`wthermostat-1.23.beta1-fas.bin.gz`**) via `/firmware` and wait for reboot.
6. **After reboot**:
   * **On `1.22-fas`**: because `2026.12.0-gmg` uses the `1.23` EEPROM layout (`0x66/0xF1` with static IP fields), `1.22-fas` (`0x64/0xF1`) safely resets EEPROM to clean defaults (no crash or corruption) and starts SoftAP **`WThermostat-<chipId>`** (password **`12345678`**). Connect to it, open **`http://192.168.4.1`**, and re-enter your Wi-Fi, MQTT, thermostat model, and clock settings (see [Configuration.md](Configuration.md)).
   * **On `1.23.beta1-fas`**: EEPROM (`0x66/0xF1`) is directly compatible — the device reconnects with all network, MQTT, thermostat, and clock settings preserved.

For 1 MB flash OTA size budgets and serial recovery details, see [Flashing.md](Flashing.md#option-4-ota-upgrade-from-122-fas--downgrade-via-wthermostat-minimal).

## Screenshots

Main Screen:

![setup_main](docs/images/Setup_Main.png)  

Network Screen:

![setup_network](docs/images/Setup_Network.png)  

Schedule Screen:

![setup_schedules](docs/images/Setup_Schedules.png)  

Live WebLog Screen:

![weblog_screen](docs/images/weblog.png)  

## Integration in Home Assistant

![homeassistant](docs/images/homeassistant.png)
![homeassistant](docs/images/hass_detail.png)
![hass_discovery](docs/images/hass_discovery.png)

### Controlling BAC in HomeAssistant

* Use Operation to Switch between 'heat', 'cool', 'fan_only' and 'off'
* Use Preset to switch between 'None' (manual), 'Scheduler' and 'eco'
* Changing temp disables scheduler and switches to preset 'None'

![homeassistant](docs/images/hass-bac.png)

### HASS Autodiscovery

WThermostatBeca supports optional Home Assistant MQTT Discovery (originally introduced in `1.08-fas`, updated in `2026.12.0-gmg` for HA 2024–2026). When enabled in Wi-Fi/Network settings, up to **7 entities** are registered under your device:
1. `climate` (BHT-002 Heat/Auto/Off or BAC-002 Heat/Cool/Fan Only/Off)
2. `sensor` — Temperature
3. `sensor` — Floor Temperature (published when Floor Sensor is enabled on BHT-002; retained topic cleared otherwise)
4. `sensor` — WiFi RSSI (`diagnostic`)
5. `sensor` — IP Address (`diagnostic`)
6. `switch` — Child Lock (`config`, controls `locked`)
7. `switch` — Switch Back to Auto (`config`, controls `switchBackToAuto`)

You can re-publish Home Assistant autodiscovery payloads on demand without rebooting by publishing to `<your_topic>/cmnd/things/thermostat/hassdiscovery`.

You must enable it at Thermostat (settings network) and of course it must be enabled in your HASS configuration.yaml file:

```yaml
mqtt:
  broker: <ip of broker>
  discovery: true
  discovery_prefix: homeassistant
```

#### Use a persistent MQTT-Broker

You should use a persistent MQTT-Broker, keeping all retained messages during reboot/restart.
HASS integrated MQTT broker is not persistent.
Otherwise all autodiscovered messages are getting lost and you must reboot all devices, to send HASS autodiscover messages again!
See: <https://www.home-assistant.io/docs/mqtt/discovery/>

Example for users of mosquitto, file mosquitto.conf:

```sh
persistence true
persistence_file mosquitto.db
persistence_location /var/lib/mosquitto/
autosave_interval 1800
# The default if not set is to never expire persistent clients.
persistent_client_expiration 24h

```

See <https://mosquitto.org/man/mosquitto-conf-5.html> for more details.

### HASS Manual Configuration

For manual Configuration here is an example for your configuration.yaml file:

**Heating:**

```yaml
climate:
  - platform: mqtt
    name: Room_Thermostat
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
    modes: [ "heat", "auto", "off" ]
    preset_mode_command_topic: "home/room/cmnd/things/thermostat/properties/preset"
    preset_mode_state_topic: "home/room/stat/things/thermostat/properties"
    preset_mode_value_template: "{{value_json.preset}}"
    preset_modes: ["away"]
    min_temp: 5
    max_temp: 35
    temp_step: 0.5
    precision: 0.5
```

**Air Conditioning:**

The BAC-002/BAC-1000 does not support auto mode. The Device (MCU) can not switch automatically between heating, cooling or fan mode.

To Switch between Automatic Scheduling and Manual Mode we use 'holdState' with the following mode: 'scheduler' and 'manual', combined with mode 'eco'.
If you choose 'None' it disables 'eco' and device jumps back to last mode (scheduler/manual).
Do not use away_mode_ combined with holdState.

```yaml
climate:
  - platform: mqtt
    name: Bedroom AC Control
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
    fan_mode_state_template: "{{value_json.fanMode}}"
    modes: [ "heat", "cool", "fan_only", "off" ]
    min_temp: 16
    max_temp: 32
    temp_step: 1
    precision: 0.5
```

If you have several thermostats you can anchor some settings while defining the first device and refer later. Example:

```yaml
climate:
- platform: mqtt
  name: Wohnzimmer_Thermostat
  availability_topic: "home/wohnzimmer/tele/LWT"
  action_topic: "home/wohnzimmer/stat/things/thermostat/properties"
  temperature_command_topic: "home/wohnzimmer/cmnd/things/thermostat/properties/targetTemperature"
  temperature_state_topic: "home/wohnzimmer/stat/things/thermostat/properties"
  current_temperature_topic: "home/wohnzimmer/stat/things/thermostat/properties"
  mode_command_topic: "home/wohnzimmer/cmnd/things/thermostat/properties/mode"
  mode_state_topic: "home/wohnzimmer/stat/things/thermostat/properties"
  preset_mode_command_topic: "home/wohnzimmer/cmnd/things/thermostat/properties/preset"
  preset_mode_state_topic: "home/wohnzimmer/stat/things/thermostat/properties"
  <<: &commonbeca
    payload_available: "Online"
    payload_not_available: "Offline"
    action_template: "{{value_json.action}}"
    temperature_state_template: "{{value_json.targetTemperature}}"
    current_temperature_template: "{{value_json.temperature}}"
    mode_state_template: "{{value_json.mode}}"
    away_mode_state_template: "{{value_json.ecoMode}}"
    modes: [ "heat", "auto", "off" ]
    preset_mode_value_template: "{{value_json.preset}}"
    preset_modes: ["away"]
    min_temp: 5
    max_temp: 35
    temp_step: 0.5
    precision: 0.5
- platform: mqtt
  name: Flur_Thermostat
  availability_topic: "home/flur/tele/LWT"
  action_topic: "home/flur/stat/things/thermostat/properties"
  temperature_command_topic: "home/flur/cmnd/things/thermostat/properties/targetTemperature"
  temperature_state_topic: "home/flur/stat/things/thermostat/properties"
  current_temperature_topic: "home/flur/stat/things/thermostat/properties"
  away_mode_command_topic: "home/flur/cmnd/things/thermostat/properties/ecoMode"
  away_mode_state_topic: "home/flur/stat/things/thermostat/properties"
  mode_command_topic: "home/flur/cmnd/things/thermostat/properties/mode"
  mode_state_topic: "home/flur/stat/things/thermostat/properties"
  preset_mode_command_topic: "home/flur/cmnd/things/thermostat/properties/preset"
  preset_mode_state_topic: "home/flur/stat/things/thermostat/properties"
  <<: *commonbeca
- platform: mqtt
  name: WC_Thermostat
  availability_topic: "home/wc/tele/LWT"
  action_topic: "home/wc/stat/things/thermostat/properties"
  temperature_command_topic: "home/wc/cmnd/things/thermostat/properties/targetTemperature"
  temperature_state_topic: "home/wc/stat/things/thermostat/properties"
  current_temperature_topic: "home/wc/stat/things/thermostat/properties"
  away_mode_command_topic: "home/wc/cmnd/things/thermostat/properties/ecoMode"
  away_mode_state_topic: "home/wc/stat/things/thermostat/properties"
  mode_command_topic: "home/wc/cmnd/things/thermostat/properties/mode"
  mode_state_topic: "home/wc/stat/things/thermostat/properties"
  preset_mode_command_topic: "home/wc/cmnd/things/thermostat/properties/preset"
  preset_mode_state_topic: "home/wc/stat/things/thermostat/properties"
  <<: *commonbeca
```

See <https://www.home-assistant.io/integrations/climate.mqtt/> for more information.

## Integration in WebThings

Since version 0.96 this firmware supports Mozilla WebThings directly. With webthings you can control the thermostat via the Gateway - inside and also outside of your home network. No clunky VPN, dynDNS solutions needed to access your home devices. I recommend to run the gateway in parallel to an MQTT server and for example Node-Red. Via MQTT you can control the thermostat completely and logic can be done by Node-Red. WebThings is used for outside control of main parameters.  
Add the device to the gateway via '+' icon. After that you have the new nice and shiny icon in the dashboard:  
![webthing_icon](docs/images/Webthing_Icon.png)  
The icon shows the actual temperature and heating state.

There is also a detailed view available:

![webthing](docs/images/Webthing_Complete.png)  

## Device-Functions

### JSON structures

The software provides different messages:

1. Thermostat State report (JSON)
2. Schedules (JSON)
3. Device (at start of device to let you know the topics and ip)
4. Logs (Plain)

#### 1. Thermostat State report

**MQTT:** State report is provided every 5 minutes, at change of a parameter or at request via message with empty payload to `<your_topic>/cmnd/things/thermostat/properties` , reports are sent to `<your_topic>/stat/things/thermostat/properties`.
The state report is sent with MQTT-retain-flag enabled.

**WebThings:** State report can be requested by: `http://<device_ip>/things/thermostat/properties`  

```json
{
  "idx":"thermostat_beca",
  "ip":"192.168.0.xxx",
  "firmware":"x.xx",
  "temperature":21.5,
  "targetTemperature":23,
  "deviceOn":true,
  "schedulesMode":"off|auto",
  "holdMode":"manual|scheduler|eco", // Special Mode for BAC-002 for HASS integration
  "ecoMode":false,
  "locked":false,
  "state":"off|heating", //only_available, if hardware is modified
  "floorTemperature":20, //only_BHT-002-GxLW
  "fanMode":"auto|low|medium|high", //only_BAC-002-ALW
  "systemMode":"cool|heat|fan_only", //only_BAC-002-ALW
  "mode":"off|auto|heat", // BHT-002: combined Mode for better home assistant support.
  "mode":"off|heat|cool|fan_only", // BAC-002-ALW
  "action":"off|idle|heating|cooling|fan" // read only current action, idle only available if hardware is modified, cooling/fan only BAC-002
}
```

#### 2. Schedules

**MQTT:** Request actual schedules via message with empty payload to `<your_topic>/cmnd/things/thermostat/schedules`, answers are reported to to `<your_topic>/stat/things/thermostat/schedules`

**WebThings:** State report can be requested by: `http://<device_ip>/things/thermostat/schedules`

```json
{
  "w1h":"06:00",
  "w1t":20,
  "w2h":"08:00",
  "w2t":15,
  ...
  "w6h":"22:00",
  "w6t":15,
  "a1h":"06:00",
  ...
  "a6t":15,
  "u1h":"06:00",
  ...
  "u6t":15
}
```

#### 3. Device Report

**MQTT:** At start of device to let you know the topics and ip to `devices/thermostat`  

**WebThings:** n.a.

```json
{
  "url":"http://192.168.0.xxx/things/thermostat",
  "ip":"192.168.0.xxx",
  "topic":"thermostat_beca/things/thermostat"
}
```

#### 4. Logs

If logging is enabled (webgui/mqtt) you will see messages like:

```sh
<your_topic>/tele/log trace: sending heartBeatCommand
<your_topic>/tele/log trace: commandCharsToSerial: 55 aa 00 00 00 00
```

#### 5. Last Will & Testament

**WebThings:** n.a.
**MQTT:** The retained message at topic '<your_topic>/tele/LWT' is set to the value "Online" if the devices comes up and your MQTT-Broker is requested to set to "Offline" as last will when device goes down.

### Modifying parameters via MQTT

Send a json with changed parameters to `<your_topic>/cmnd/things/thermostat/properties`.  
Send a json with changed schedules to `<your_topic>/cmnd/things/thermostat/schedules`.
You also can change single values by sending the value to `<your_topic>/cmnd/things/thermostat/properties/parameterName`.

Examples:

```sh
# set device on
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties/deviceOn  -m "true"

# set device to heating
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties/mode  -m "heat"

# set target temperature
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties/targetTemperature  -m "23.5"

# set target temperature (json)
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties -m '{"targetTemperature":23.00}'

# set target temperature and mode (json)
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties -m '{"targetTemperature":22.00,"mode":heat}'

# set device to auto (target temperature controlled by MCU-Scheduler)
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/properties/mode -m "auto"

# just request properties
mosquitto_pub -h mqtt  -t home/test/cmnd/things/thermostat/properties -n

# request properties and show answer directly
mosquitto_rr -h mqtt -t home/test/cmnd/things/thermostat/properties  -n -e home/test/stat/things/thermostat/properties


# Change Schedules (here: weekday schedules)
mosquitto_pub -h mqtt -t home/test/cmnd/things/thermostat/schedules -m \
'{"w1h":"06:00","w1t":20.00,"w2h":"08:00","w2t":15.00,"w3h":"11:30","w3t":15.00,"w4h":"13:30","w4t":15.00,"w5h":"17:00","w5t":23.00,"w6h":"23:00","w6t":15.00}'

# disable MQTT logging
mosquitto_pub -h mqtt -t home/test/cmnd/things/logging/properties/logLevel -m "silent"

# set to level trace (available: silent|fatal|error|warning|notice|trace|verbose)
mosquitto_pub -h mqtt -t home/test/cmnd/things/logging/properties/logLevel -m "trace"

# show logs
mosquitto_sub -h mqtt -v -t "home/test/tele/log/#"

# trigger Home Assistant MQTT autodiscovery immediately
mosquitto_pub -h mqtt -t "home/test/cmnd/things/thermostat/hassdiscovery" -n

# toggle switchBackToAuto via MQTT (persists in EEPROM)
mosquitto_pub -h mqtt -t "home/test/cmnd/things/thermostat/properties/switchBackToAuto" -m "true"

# send MCU command by MQTT
mosquitto_pub -t "home/test/cmnd/things/thermostat/mcucommand" -m "55 aa 00 1c 00 08 01 14 09 0c 10 30 0f 06"

```

### MQTT Explorer

For MQTT Troubleshooting i suggest MQTT Explorer, which can be found at <https://github.com/thomasnordquist/MQTT-Explorer>

## How it works

### Hardware and serial communication

The Hardware itself has two Microcontrollers:

* **The MCU, the Main Controlling Unit.**
  * The software on the MCU gets not upgraded with WThermostat, so no changes are possible here!
  * It controls Temperature, Display, the Relay, Scheduling, has RTC, etc.
  * Sonix SN8F57083 8 bit Microcontroller
* **The ESP8266-based Tuya-WiFi-Module.**
  * ___The Software of ESP can be flashed with this Open Source WThermostat___
  * There is a serial connection between MCU and ESP. Via this connection we can control the MCU
  * Only the WiFi-Versions of thermostats have the ESP-Module.

Both devices are communication using a binary serial protocol, called "MCU protocol". See [Tuya Cloud Universal Serial Port Access Protocol_Tuya Smart_Docs.pdf](./docs/Tuya%20Cloud%20Universal%20Serial%20Port%20Access%20Protocol_Tuya%20Smart_Docs.pdf)

Because ESP8266 runs with 3.3 Volt and Sonix MCU runs with 5.0 Volt the Serial-TTL-Level gets shifted with transistors.

![HowItWorks](docs/images/how-it-works.png)

### Can you add xxx as a feature

I have been often asked if I can implement a specific feature.
Often the answer is: Because all internal routines (reading temperature, controlling the relay, reading the buttons, controlling the display) are controlled by MCU, which still runs proprietary closed source software, the behavior cannot be changed!

## Don't like it or it doesn't work

Flash the original firmware (see installation). Write me a message with your exact model and which parameter was not correct. Maybe your MQTT-server received some unknown messages - this would be also helpful for me. Again: I have tested this only with model BHT-002-GBLW. If you have another device, don't expect that this is working directly.

## Build this firmware from source and contributing

For building from sources and coding i suggest VS Code and PlatformIO. You can also use Gitpod.

### Visual Studio Code: Install and Prepare to build

* Install [Visual Studio Code](https://code.visualstudio.com/) and [PlatformIO](https://platformio.org/).
* Type:

```sh
git clone https://github.com/gabriele-mg/WThermostatBeca
cd WThermostatBeca
# download dependant library WAdapter
git submodule init
git submodule update
```

* Open the folder 'WThermostatBeca' in VS Code
* Go to PlatformIO Alien Icon on the left
* Open in Tree "wthermostat" and click General/Build
  * Binary Firmware can be found in `build_output/firmware/wthermostat-2026.12.0-gmg.bin` (and `-minimal`, compress with `gzip -9` for `.bin.gz` OTA images)

All dependant arduino-libraries (DNSServer, EEPROM (for esp8266), ESP8266HTTPClient, ESP8266mDNS, AsyncWebServer, ESP8266WiFi, Hash, NTPClient, Time.) will be downloaded automatically (defined in platform.ini) and the necessary WAdapter library from <https://github.com/fashberg/WAdapter> (git submodule).

You probably want to specify your own Port-Settings. Copy ``platformio_override.sample.ini`` to ``platformio_override.ini`` and define your stuff.

#### Environments wthermostat / wthermostat-minimal / wthermostat-debug and bin.gz

There are 3 environments:

1. wthermostat: this is the default production environment.

2. wthermostat-minimal: this is the minimal version. No MQTT and no Thermostat Support, meant for OTA Upgrading when standard is too small. After flashing minimal do an upgrade to normal.

3. wthermostat-debug: this is the debug/development version.  DO NOT FLASH TO THERMOSTAT HARDWARE! There is debugging output to serial interface which will confuse Thermostat-MCU. Upload to USB-Connected development ESP8266 board (Node MCU or Wemos D1 Mini pro) and monitor the output in vscode/pio-monitor.

bin vs bin.gz: You can directly upload a gzipped (compressed) firmware via OTA

### Cloud Development using Gitpod

You can open and compile this Project on Gitpod. You need a GitHub account, 50 hours are free per month - don't forget to stop the workspace.

Just click

[![Open in Gitpod](https://gitpod.io/button/open-in-gitpod.svg)](https://gitpod.io/#https://github.com/gabriele-mg/WThermostatBeca)

The fist build starts automatically.
You can download the firmware by right-clicking in the Project-Explorer the file located at `build_output/firmware/wthermostat-2026.12.0-gmg.bin` and then choose Download.

### Some commands

* Build normal firmware:
``platformio run -e wthermostat``
* Build minimal interim firmware:
``platformio run -e wthermostat-minimal``
* Build all firmwares:
``platformio run``
* Get latest version and dependant libraries.
``git pull ; git pull --recurse-submodules``
* Upgrade PlatformIO:
``platformio upgrade --dev``
* Upgrade Dependencies:
``platformio pkg update ; platformio pkg install``
* Build wthermostat:
``pio run -e wthermostat``
* Check/Lint wthermostat:
``pio check -e wthermostat``
* upload wthermostat via ip:
``python pio/espupload.py -u <IpOfDevice> -f $SOURCE``

### GitHub Actions, Pull-Requests

After every push or pull-request the code is build automatically on github.

Check out [/actions](/actions), you can also download the built-firmware for each commit at the bottom of the "Summary" at "Artifacts".

Feel free the request a [PR](/pulls).
