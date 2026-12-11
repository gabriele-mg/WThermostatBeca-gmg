# Changelog

## Version 2026.12.3-gmg (2026-12-11)

**Release:** [`v2026.12.3-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/tag/v2026.12.3-gmg) · **Diff:** [`v2026.12.2-gmg...v2026.12.3-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/compare/v2026.12.2-gmg...v2026.12.3-gmg)

Feature release adding configurable **mDNS (`.local`)** LAN discovery enabled by default with optional custom hostname support in Network settings.

### Configurable mDNS (`.local`) LAN Discovery (`WMdns.h`, `WThermostat.cpp`, `WBecaDevice.h`, `ui/`)
* **Enabled by default (`<device_name>.local`)**: added `WMdnsDevice` (`#ifndef MINIMAL`) registering the mDNS HTTP/WebThings responder on Wi-Fi STA connection using the sanitized device name (lowercase, all whitespace stripped, max 32 chars, trailing `.local` removed) instead of the raw IP address.
* **Custom hostname & restore to default (`/wifi`, `/save_network`)**: added **Enable mDNS (.local)** toggle, live `http://<name>.local` preview, `Default` / `Custom` status badge, **Custom mDNS hostname (optional)** field with `.local` suffix, and **Restore default** button inside Network settings (`ui/common.js`, `ui/style.css`), saved via the existing **Save config and reboot** button. Clearing or emptying the custom field restores the sanitized device name automatically.
* **EEPROM compatibility & migration**: stores mDNS settings (`mdnsMagic=0xA5`, `mdnsFlags`, 32-byte `mdnsCustom`) at the tail of the existing `0x66/0xF1` EEPROM layout with single-commit initialization on upgrade from previous versions, keeping `1.22-fas` ↔ `wthermostat-minimal` upgrade/downgrade paths untouched.
* **Diagnostics & API**: added `GET /api/mdns` (returns `enabled`, `isCustom`, `defaultName`, `customName`, `effectiveName`, `fqdn`, `active`), exposed `mdnsEnabled` and `mdnsHost` in `GET /api/state`, displayed the `.local` hostname in the home dashboard subtitle (`ui/home.js`), and added mDNS status and clickable link rows to `/info`.

### Build Sizes (`2026.12.3-gmg`, ESP8266 1 MB)
* **`wthermostat-2026.12.3-gmg`**: `482,064 B` `.bin` / `341,817 B` `.bin.gz` (Flash `46.7%` / `477,911 B`, RAM `42.2%` / `34,552 B`).
* **`wthermostat-minimal-2026.12.3-gmg`**: `356,672 B` `.bin` / `254,599 B` `.bin.gz` (Flash `34.4%` / `352,515 B`, RAM `38.2%` / `31,280 B`).

## Version 2026.12.2-gmg (2026-12-10)

**Release:** [`v2026.12.2-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/tag/v2026.12.2-gmg) · **Diff:** [`v2026.12.1-gmg...v2026.12.2-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/compare/v2026.12.1-gmg...v2026.12.2-gmg)

Maintenance release focused on Web UI navigation stability on ESP8266, full mobile compatibility in the Weekly Schedules editor, and `.bin.gz` OTA file selection across mobile and desktop browsers.

### Web UI Navigation & ESP8266 Memory Stability (`WBecaDevice.h`, `WLogDevice.h`, `ui/`, `pio/web_assets.py`)
* **Zero-heap `/config` dashboard**: moved `/config` HTML out of `AsyncResponseStream` / `printf_P` into pre-compressed `PROGMEM` assets (`ui/home.html` → `GMG_HOME_HTML_GZ`), eliminating heap spikes and `503 Busy` / truncated responses during navigation.
* **Sub-3 KB response payloads & canonical redirects**: moved the Weekly Schedules editor layout into `ui/schedules.js` (`GMG_SCHEDULES_JS_GZ`) so `/thermostat_schedules` (`730 B`) and `/thermostat` (`2,969 B`) stay under ESP8266 `AsyncResponseStream`'s `3,096 B` initial buffer; redirected `/config/` (`302` → `/config`) and aligned Home Assistant `configuration_url` to `/config`.
* **Clean browser history & `bfcache` recovery**: converted legacy `GET <form action="/config">` (`Back to Home`) buttons to `<a class="btn" href="/config">` to eliminate `/config?` history pollution, normalized relative `save_*` form actions to `/save_*`, highlighted active navigation pills on `/save_*` routes with horizontal auto-scroll on a single-row 9-item `.top-bar`, added `WT.onLeave` cleanup for in-flight `AbortController` fetches and `/wslog` WebSockets on page leave (`pagehide` / navigation), slowed dashboard `/api/state` polling to `5s`, and added `pageshow` / `visibilitychange` state recovery.
* **Deterministic cache busting**: added `__VER__` cache-busting query strings (`?2026.12.2-gmg`) across all static UI assets (`Cache-Control: public, max-age=86400`) and `Cache-Control: no-store, no-cache, must-revalidate` on JSON `/api/*` endpoints.

### Weekly Schedules Editor & Mobile Layout (`WBecaDevice.h`, `ui/schedules.js`, `ui/style.css`, `ui/dial.js`)
* **Fixed `< 10°C` encoding & JSON API (`WBecaDevice.h`)**: changed `getSchedulesValue()` from `dtostrf(val, 4, 1, ...)` to `dtostrf(val, 1, 1, ...)` (removing the leading space `" 5.0"` that broke WebKit inputs), added `schedulesDataPoint` fallback (`0x65`/`0x68`) in `schedulesToMcu()`, and added `GET` / `POST /api/schedules` sharing `applyAndValidateSchedules()` validation and rollback with `/save_thermostat_schedules`.
* **iOS / Mobile compatibility & touch layout**: removed `required` attributes from hidden tabs, switched temperature fields to `<input type="text" inputmode="decimal">` with decimal comma support (`8,5`), added `−`/`+` steppers and auto-switch to the first invalid tab on validation errors, normalized `<input type="time">` sizing on iOS WebKit, stacked period rows (`Time` and `Temp (°C)`) on screens `<= 600px` with `44px` touch targets, aligned Workdays/Saturday/Sunday tabs into a 3-column equal grid, prevented timeline segment label clipping, added `env(safe-area-inset-*)` mobile padding and `16px` mobile inputs to avoid iOS auto-zoom, and guarded `setPointerCapture` in `ui/dial.js`.

### OTA Firmware Upload Fix (`/firmware`, `ui/common.js`)
* Removed the restrictive compound `accept='.bin, .bin.gz'` attribute on `/firmware` (`lib/WAdapter` remains unmodified upstream HTML) so browsers on iOS, Android, and desktop allow selecting `.bin.gz` compressed OTA images alongside `.bin`, paired with client-side extension and available flash-size checks.

### Build Sizes (`2026.12.2-gmg`, ESP8266 1 MB)
* **`wthermostat-2026.12.2-gmg`**: `476,896 B` `.bin` / `337,411 B` `.bin.gz` (Flash `46.2%` / `472,743 B`, RAM `42.1%` / `34,456 B`).
* **`wthermostat-minimal-2026.12.2-gmg`**: `356,672 B` `.bin` / `254,597 B` `.bin.gz` (Flash `34.4%` / `352,515 B`, RAM `38.2%` / `31,280 B`).

## Version 2026.12.1-gmg (2026-12-10)

Stable release (promoted from `2026.12.1-beta1-gmg`) introducing a modern, responsive **Dark / Light Web UI** and **HTTP JSON/Control API** inspired by [`labodj/WThermostatBeca-labo`](https://github.com/labodj/WThermostatBeca-labo), while keeping the `0x66/0xF1` EEPROM layout and `wthermostat-minimal` upgrade/downgrade paths intact.

### Modern Local Web UI & Assets (`ui/`, `pio/web_assets.py`)
* **Interactive Home Dashboard (`/config`)**: responsive desktop/mobile layout with automatic Dark/Light theme (`prefers-color-scheme`) plus persistent manual toggle (`Light UI` / `Dark UI`), interactive 270° SVG rotary temperature dial with touch/pointer/keyboard and `±step` controls, live `/api/state` polling (`3s`), Mode/Preset/Fan segmented buttons (`BHT-002-GxLW` and `BAC-002-ALW`), quick toggles (`Keypad Lock`, `Eco Mode`, `Switch Back to Auto`), next schedule summary (`nextResumePeriod()`), collapsible Settings & Tools drawer (`Reinit MCU`, `Reboot Device`, `Push HA Discovery`, `Remove HA Discovery`).
* **Modernized Weekly Schedules (`/thermostat_schedules`)**: Workdays (1–5) / Saturday (6) / Sunday (7) day-group tabs, color-coded 24-hour thermal timeline preview, quick copy between day groups, `Undo` / `Discard`, and client-side + server-side chronological validation (`P1–P6`) with automatic rollback (`WBecaDevice.h`) if out-of-order or out-of-range values are submitted.
* **Live WebLog, Config, Info & Safety (`WLogDevice.h`, `WClock.h`, `WBecaDevice.h`)**:
  * WebSocket status pill (`Connected` / `Disconnected` / `Paused`), `Pause`, `Clear`, `Copy`, and `Auto-scroll` controls on `/logging_weblog`.
  * Confirmation prompt (`/thermostat_reinit` → `/save_thermostat_reinit?confirm=1`) before restarting the MCU serial handshake.
  * Added `Keypad Lock`, `Switch Back to Auto`, `MQTT Status`, and `MQTT Base Topic` rows to `/info`.
  * Unified responsive styling across `/wifi`, `/clock`, `/thermostat`, `/logging`, `/info`, and `/firmware`, preserving WAdapter legacy JS globals (`eb`, `qs`, `sp`, `c`, `hideStaticIpGroup`, `hideMqttGroup`, `disableBtn`), dimming Floor Sensor when `BAC-002-ALW` is selected, adding an OTA size checker and `Back to Home` button on `/firmware`, and updating fork documentation links to `gabriele-mg/WThermostatBeca-gmg`.
* **Zero-Node.js Asset Packer (`pio/web_assets.py`, `platformio.ini`)**: deterministic Python 3 build hook packing `ui/{style.css,common.js,dial.js,home.js,schedules.js,weblog.js}` into gzipped `PROGMEM` arrays (`web_assets_gz.h`, `13,159 B` total gzipped in flash) for `wthermostat` and `wthermostat-debug` only (`wthermostat-minimal` remains excluded and unchanged).

### HTTP JSON & Control API (`WBecaDevice.h`)
* Added `GET /api/state`, `POST /api/control` (`power`, `targetTemperature`, `mode`, `preset`, `fanMode`, `ecoMode`, `locked`, `switchBackToAuto`), `POST /api/hassdiscovery` (`remove=0|1`), and `Accept: application/json` negotiation on `GET /config`.
* Fixed `GET /things/thermostat/schedules` (previously returned `404`) by registering `bindWebServerCalls(webServer)` inside `WBecaDevice::webserverInitHook()`.

### Documentation & Release Channels
* Created dedicated [`BETA.md`](BETA.md) for all future beta/pre-release previews, notes, and testing instructions so [`README.md`](README.md) always reflects the latest stable release only.
* Updated [`README.md`](README.md), [`Flashing.md`](Flashing.md), [`Configuration.md`](Configuration.md), and `docs/images/*.png` screenshots (`BHT-002-GxLW` and `Minimal`) for stable `2026.12.1-gmg`.

### Verified Build Sizes (ESP8266 1 MB)
* `wthermostat-2026.12.1-gmg`: `475,568 B` `.bin` / `333,025 B` `.bin.gz` (Flash `46.0%` / `471,419 B`, RAM `41.8%` / `34,264 B`) — fits direct `.bin.gz` OTA from `1.22-fas` and `2026.12.0-gmg` with `~540 KB` free OTA space.
* `wthermostat-minimal-2026.12.1-gmg`: `356,672 B` `.bin` / `254,599 B` `.bin.gz` (Flash `34.4%` / `352,515 B`, RAM `38.2%` / `31,280 B`) — UI and EEPROM layout untouched.

## Version 2026.12.0-gmg (2026-12-09)

Fork by @gabriele-mg based on `fashberg/WThermostatBeca` (`1.23.beta1-fas` / `b53a414`) and `klausahrenberg/WThermostatBeca`.

### Home Assistant MQTT Autodiscovery (HA 2024–2026)

* Updated `climate.mqtt` discovery templates (`MQTT_HASS_AUTODISCOVERY_CLIMATE`, `MQTT_HASS_AUTODISCOVERY_AIRCO`) for modern Home Assistant schemas:
  * Added `def_ent_id` (`default_entity_id`) sanitized to `[a-z0-9_]` across all discovered entities (`climate`, `sensor`, `switch`), replacing deprecated/removed `object_id`
  * Set distinct hardware model in device info (`dev.mdl`: `BHT-002-GxLW` / `BAC-002-ALW`)
  * Fixed `min_temp`, `max_temp` and `temp_step` to unquoted JSON numbers, with `temp_step` set strictly to the device step (`0.5` or `1.0`), and added explicit `"temp_unit": "C"`
  * Added `fan_modes: ["auto","low","medium","high"]` and `fan_mode_stat_tpl` normalization (`""`/`"none"` → `"None"`) for `BAC-002-ALW`
* Updated sensor templates (`Temperature`, `Floor Temperature`, `WiFi RSSI`, `IP`):
  * Added LWT availability (`avty_t`, `pl_avail`, `pl_not_avail`) to all sensors
  * Added `stat_cla: "measurement"` on temperature/RSSI sensors and `ent_cat: "diagnostic"` on WiFi RSSI & IP sensors
* Added `switch` discovery entities for `Child Lock` (`locked`) and `Switch Back to Auto` (`switchBackToAuto`) with `ent_cat: "config"`, boolean value templates and LWT availability
  * Fixed `WBecaDevice::saveSettings()` to sync `BECABITS1_SWITCHBACKOFF` before `network->getSettings()->save()` so MQTT/HA changes to `switchBackToAuto` persist across reboots
* Added retained empty-payload cleanup (`""`) for `_floorsensor` when disabled or on `BAC-002`, full 7-topic cleanup when `removeDiscovery` is true, and real `bool` delivery aggregation in `sendMqttHassAutodiscover()`
* Added `<your_topic>/cmnd/things/thermostat/hassdiscovery` command in `handleUnknownMqttCallback()` to re-send Home Assistant autodiscovery without rebooting

### Tuya MCU Protocol, Thermostat Logic & Bugfixes

* **Hardened UART frame parser (`WBecaDevice.h`)**: added bounds checks on `receivedCommand[1024]`, `0x55 0x55 0xAA` preamble resynchronization, 250 ms inter-byte frame timeout, checksum recovery (`resyncReceiveBuffer()`), removal of local `commandLength` variable shadowing, `commandLength >= 1` payload guards, and fixed-size buffers in Product ID (`0x01`) and `commandHexStrToSerial()`
* **MCU anti-loopback & initialization (`WBecaDevice.h`)**: added `internalStateUpdate` (`isSuppressingMcuTx()`) suppression on derived property updates (`mode`, `action`, `preset`, `holdState`, `targetTemperature`) to stop echo storms toward MCU; added retry timeouts (`3000 ms` / `1500 ms`) to `mcuInitialize()`; preserved MCU `DP 0x02` target temperature at boot in `AUTO` mode before NTP sync
* **Device step temperature protocol (`WBecaDevice.h`)**: preserved 1-byte protocol encoding/decoding on `DP 0x02` (`receivedCommand[13]`), `DP 0x03` / `DP 0x66` (`int8_t(receivedCommand[13])`), and TX `{0x55, 0xAA, 0x00, 0x06, 0x00, 0x08, 0x02, 0x02, 0x00, 0x04, 0x00, 0x00, 0x00, dt}` with `lround()` + `constrain(0, 255)`
* **Thermostat mode, relay simulation & schedules (`WBecaDevice.h`)**:
  * Fixed `BHT-002` `mode="off"` so it turns `deviceOn` off without overwriting `schedulesMode`
  * Fixed changing `targetTemperature` while in `AUTO` so `targetTemperatureManualMode` updates and switches MCU cleanly to manual mode; guarded unsupported `BAC-002` `mode="auto"` and `preset` changes when `off`
  * Fixed `STATE_COOLING`/`STATE_FAN` enum registration (`BAC-002` instead of `BHT-002`), initial `state` (`STATE_OFF`), `action` computation on `fan_only` and boot deadband (`idle`)
  * Fixed Sunday morning schedule rollover underflow `(weekDay + 6) % 7`, signed `int` bounds checking in `getSchedulesValue()`/`processSchedulesKeyValue()`, `getSchedulesValue()` scaling by `getTemperatureFactor()`, `lastScheduleNotify` `MINIMUM_INTERVAL` rate limiting, and `epochTime` argument in `sendActualTimeToBeca()`
  * Fixed `/thermostat` config page `deadzoneTemp` field value (was hardcoded to `1`) and `"Cooling-Relay at GPIO 4"` label; accepted both `wifistation` and `wfistation` MQTT commands
* **Clock (`WClock.h`)**: initialized `lastRun = 0` in constructor, wrap-safe millis throttling, fixed `LEAP_YEAR(year + 1970)` in `BreakTime()`, fixed memory leak & null-pointer handling in `parseTimeZone()`, and widened `snprintf_P` formatting buffers
* **Logging (`WLogDevice.h`)**: stopped overwriting `logLevelWebByte` to `LOG_LEVEL_TRACE` on every boot, gave `logLevelWeb` its own property ID `PROP_LOGLEVELWEB`, and removed out-of-bounds write `data[len] = 0` in WebSocket handler
* **Main loop & MCU network state (`WThermostat.cpp`)**: reported `MCU_NETWORKMODE_CONNECTED` vs `MCU_NETWORKMODE_CONNECTEDCLOUD` accurately when MQTT is disabled or disconnected; reduced `loop()` `delay(50)` to `delay(5)` for faster serial responsiveness

### OTA Upgrade, `wthermostat-minimal` & Downgrade Support

* Set `appversion = 2026.12.0-gmg` in `platformio.ini` (resulting in `2026.12.0-gmg` and `2026.12.0-gmg-minimal`)
* Assigned dedicated `FLAG_OPTIONS_APPLICATION = 0xFE` when compiled with `-DMINIMAL`, preventing `-minimal` from overwriting `0xF1` if `/wifi` is saved during an interim upgrade or downgrade
* Updated `settingsNeedsUpdate()` guard in `WThermostat.cpp` to check `!getSettingsNetworkIsCurrent() || !getSettingsApplicationIsCurrent()`, avoiding unnecessary EEPROM writes on reboot; called `network->deleteSettingsOld()` under `-DMINIMAL` to free heap before OTA upload
* Updated `[env:wthermostat-minimal]` `lib_deps` in `platformio.ini` (removed unused `Time` and `NTPClient`)
* Verified 1 MB flash sizes and OTA budgets:
  * `wthermostat-2026.12.0-gmg`: `449,552 B` `.bin` / `313,194 B` `.bin.gz` (RAM `41.6%`, Flash `43.5%`) — supports direct `.bin.gz` OTA from `1.22-fas` as well as two-step via `-minimal`
  * `wthermostat-minimal-2026.12.0-gmg`: `356,672 B` `.bin` / `254,600 B` `.bin.gz` (RAM `38.2%`, Flash `34.4%`) — verified transparent downgrade to `1.23.beta1-fas` and safe SoftAP-reset downgrade to `1.22-fas`

### Documentation

* Updated `README.md`, `Flashing.md`, `Configuration.md`, and `Installation.md` with step-by-step `1.22-fas` OTA upgrade and `wthermostat-minimal` downgrade procedures, SoftAP `WThermostat-<chipId>` details, Static IP & Home Assistant autodiscovery documentation, and fixed broken links/heading numbering

## Version 1.23-fas

* Support for static IP-Addresses - thanks to @N-b-dy
* Support for current IP-Address sensor for Home Assistant - thanks to @Henry-Sir
* Fix for new Home Assistant Autodiscovery format  (fixes [#205](https://github.com/fashberg/WThermostatBeca/issues/205))

## Version 1.22-fas

* Fixes invalid JSON responses/escaping (fixes #153)
* Fixes MQTT-Reconnect
* Doc updates

## Version 1.21-fas

* reimplemented Away-Mode with Preset (Heating and A/C)
* fixed scheduler-Mode with Preset 'Scheduler' (A/C)
* updated docs and samples

## Version 1.20-fas

### Changes in this Release

* HA 2022.9 compatibility #153, #146. Thanks to @labodj
* Update to latest dependencies and compatibility @labodj/@fashberg
* decreased minimum temp by @zawasp  / #98
* removed away-mode @jressel01 #148

### And Build CI updates

* moved from travis-ci to github-actions @fashberg

## Version 1.19-fas

* Fix/Enhancement #54: If enabled, all single Properties are sent out every notification interval, not only if changed
* Fix #52: Documentation on SSID and renamed Wifi to WiFi
* Fix #53 and #64: Boolean Values wrong

## Version 1.18-fas

* Fixed Relay State Calculation #26 again
* Daylight Saving Bug #62 fixed

## Version 1.17-fas

* Fix Relay State Calculation #26 - thanks IATkachenko
* Fix reported targetTemperature for Schdule Mode #50

## Version 1.16-fas

* NewFeature: RelayStateCalculation - shows current state of heating/cooling
* NewFeature: WLAN Signal Level (RSSI) visible (MQTT, Info-Page, HASS)
* NewFeature: Full Support for BAC-002 with Home-Assistant autodiscovery
* HASS Climate Autodiscovery BAC-002
  * removed 'auto' from Read/Write-Property ``mode`` (not supported by device). Valid Modes: ``["heat","cool","fan_only","off"]``
  * Read/Write-Property ``holdState`` with possible values ``["scheduler", "manual", "away"]`` - switches between Scheduler, Manual and Eco-Mode
  * Fixed fanMode behaviour (auto-mode now working, setting fan does not switches to fan_only)
  * Fixed manual configuration snippet in README.md
* NewFeature: Live WebLog in Browser (WebSockets)
* NewFeature: Workaround for imprecise clock on LCD
* NewFeature: All Information on Info-Page
* Develpment: Gitpd support (<https://github.com/fashberg/WThermostatBeca#cloud-development-using-gitpod>)
* Develpment: Travis CI support (<https://travis-ci.org/github/fashberg/WThermostatBeca>)
* Develpment: platformio_override.ini documentation and sample
* Small Fixes/Enhancements
  * ecoMode temperature Fixed to 20 degrees (not changeable in MCU) #32
  * WebThings autodiscovery fix
  * IceBucketChallenge: Support for negative temperatures
  * Apple Captive Portal support
  * Case Insensitive true/false (HomeAssistant Uses "True" if boolean values are enabled) #32
  * Typos

## Version 1.15-fas

* Bugfix issue #20: Hardware Hacks not saved (thanks ilkkaolavas)
* Bugfix: no instant mqtt reconnect after network-reset mode
* New: floorSensor configurable (default off). If Off: not shown in MQTT/WebThings
  * If enabled und HASS-Autodiscovery also enabled: show additional Sensor in HASS
* New: Support changing switchBackToAuto via MQTT
  * saved in EEPROM permanently on Change
  * mosquitto_pub -h mqtt -t TOPIC/cmnd/things/thermostat/properties/switchBackToAuto  -m "true"
* Bugfix: Crash on setting non-existant property using MQTT
* Bugfix: No default clock settings after fresh install
* Improvement: Show empty Passwordfield if password is empty instead of \_\_NOCHANGE__
* by Folke Ashberg <folke@ashberg.de>

## Version 1.14-fas

* MQTT Last Will & Testament (topic/tele/LWT)
* MQTT Hass Availibility Topic Support (also with autodiscover)
* Support for switching back automatically from manual temperature to scheduled temperature
* Reading NetworkSettings support for 1.00-1.11 and 1.xx-fas Versions
* Writing NetworkSettings same way Version >=1.09 does
* Changed '_' in default hostname to '-' to be RFC952 compliant
* Changed default Hostname to "Thermostat" (to fit hostname in 16 chars)
* Show passwords fields in ClearText on Request
* by Folke Ashberg <folke@ashberg.de>

## Version 1.13-fas

* Never use thirteen (tm)

## Version 1.12-fas

* HASS Autodiscovery interval fix #10 (thanks again austwhite)
* installation documentation
* by Folke Ashberg <folke@ashberg.de>

## Version 1.11-fas

* HASS Autodiscovery Fix and Improvements
* by <https://github.com/austwhite>
* platform.io automatic firmware naming
* documentation updates
* fixed targetTemp wrong on change from scheduleMode to Manual #9 (thanks austwhite)
* by Folke Ashberg <folke@ashberg.de>

## Version 1.10-fas

* introduced -minimal version for interim-upgrade on small sketch size
* new "action" property for hass - thanks austwhite
* keep only WLAN settings from compatibility Firmware
* Fix too less page-buffor for startpage (reboot button missing)
* Uptime seconds fix
* by Folke Ashberg <folke@ashberg.de>

## Version 1.09-fas

* WebThings back working (/things) - thanks erelor
* Optional sending of changed values to its own MQTT topic with no JSON - thanks Bettman66
* by Folke Ashberg <folke@ashberg.de>

## Version 1.08-fas

* New Feature: Supports now Climate Autoconfiguration for Home Assistant (optional)
* New Feature: Switch Off (middle-button), then Longpress Down-Button, Beca switches to AP-Mode with default Password
* Automatic Wifi Fallback now optional
* Bugfix state cooling (wrong setting in EPROM, was not configurable)
* Temperature Precision 0.5/1.0
* some upstream fixes from klausahrenberg 1.03
* by Folke Ashberg <folke@ashberg.de>

## Version 1.07-fas

* Device goes to AP-Mode if Wifi is not available/fails and switches back after 5 Minutes
* enabled WLAN auto-reconnect
* current Passwords not outputted to websites
* config page opens automatically as captive Portal on android devices if in AP mode
* Clock NTP Resync fix
* uptime in clock status
* fixed several memleaks
* by Folke Ashberg <folke@ashberg.de>

## Version 1.06b

* fixed json buffer size (WebThings)
* by Folke Ashberg <folke@ashberg.de>

## Version 1.05b

* Fix for heating/cooling devices (systemMode/fanMode)
* by Folke Ashberg <folke@ashberg.de>

## Version 1.04b

* moved webthings-page to /webthings (DNS-Discovery adopted)
* root-page is now config-page
* new Logging to MQTT
  * old logMcu removed
* removed worldtimeapi and implemented own offline hanling of timezone and daylightsaving
* schedules editable on web GUI
* send changed schedules via MQTT if changed manually on device
* PLEASE CHECK all Settings after Upgrade!
* by Folke Ashberg <folke@ashberg.de>

## Version 1.03b

* fix: Scheduler: wrong MQTT returned on empty payload.
  requesting mqtt <your_topic>/cmnd/things/thermostat/schedules with empty payload suppose to return json to the <your_topic>/stat/things/thermostat/schedules
  but returned to <your_topic>/stat/things/thermostat/properties
  Thanks to nimda5 <https://github.com/klausahrenberg/WThermostatBeca/pull/81#issuecomment-598461168>
* fix: scheduler gave no MQTT response every 2nd command
* fix: responded twice on empty payload
* by Folke Ashberg <folke@ashberg.de>

## Version 1.02b

* Fix: logMcu command is now working again (&lt;TOPIC&gt;/cmnd/things/thermostat/properties/logMcu)
* Fix: manual temperature change on device now updated in realtime
* stats/things/thermostat now with MQTT-Retain-Flag
* stats/things/thermostat now every 60 seconds
* more debug and log messages with logMcu
* by Folke Ashberg <folke@ashberg.de>

## Version 1.01b

* MQTT Topics devided into 'cmnd' for receiving and 'stat' for sending
* Added new paramter 'Mode' controlling and monitoring both parameters deviceOn and schedulesMode
* Better Home Assitant Support
* by Folke Ashberg <folke@ashberg.de>

## Version 1.00

* Fix: ESP disconnected and was not reconnecting automaticly

## Version 0.99

* Serveral fixes for webinterface (e.g. Upload in Chrome was not working)
* Fix schedules. ESP was hanging in endless loop in last 2 schedules of day

## Version 0.98

* Webserver can't be disabled anymore to ensure that thermostat can configered all the time
* MQTT port can be configured now
* Serveral fixes for webinterface (Saved message, no timeout, clock settings)

## Version 0.97

* Improved behavior for targetTemperature. If target is changed via MQTT/Webthing and thermostat is in 'auto mode', the thermotat switches in 'manual mode' now. Before only the target for 'manual mode' was changed, but had no effect when thermostat was in 'auto mode'
* Fix: targetTemperature gives correct actual value now, when in 'auto mode'

## Version 0.96

* Supports Mozilla Webthings, properties like temperature, desiredTemperature, On/Off, manualMode are available in a fancy web interface which can control the device outside your home network also. MQTT still supports more properties.
* Device configuration via Web-Interface added for things like: Model, NTP-Server, Timezone API, Weekday offset
* Heating relay status supported. To make this work, a hardware modification is needed: 2x10kOhm resistors have to be soldered to IO 5 of the ESP. For detailed description with pictures, see here: <https://github.com/klausahrenberg/ThermostatBecaWifi/issues/17#issuecomment-552078026>
* ArduinoJson library removed, own json creation and parsing implemented
* ESPAsyncWebServer library removed because of memory issues
* Fix: Automatic reconnection after loss of network should work now

## Version 0.95

* Fix: Buffer for time zone sync increased again to 1024. Length of "http://worldtimeapi.org/api/ip" response had increased because of new parameters

## Version 0.94

* Fix: Schedule temperature can now set in 0.5 steps

## Version 0.93

* Fix: Property "systemMode": Changing of cooling mode at the device should trigger an mqtt message now.
* Fix: Property "schedules": Changing of schedules at device should trigger mqtt messages now.

## Version 0.92

* Fix: Property "systemMode" corrected

## Version 0.91

* Property "systemMode" for model BAC-002-ALW added; possible values: "cooling"|"heating"|"ventilation"
* Property "schedulesDayOffset" added (default: 0); details see description
* Property "thermostatModel" added; values "BHT-002-GBLW"|"BAC-002-ALW"; only readable. Model will be configered by the firmware based on the results of the MCU at device initialization
* Property "actualFloorTemperature" only in device state message included at model BHT-002-GBLW
* Property "fanSpeed" and "systemMode" only in device state message included at model BAC-002-ALW
* Removed some detail informations about the time sync from standard device state message. Details must be requered with a separate clock command
* Fix: schedules for model BAC-002-ALW should now read correctly out of the device
* Fix: wrong clock time zone calculation corrected, if DST was active

## Version 0.9

* Fix: logMcu command is now working
* Fix: webService command is now working: README.md corrected to command 'webServer'. However, now are both words working.
* Fix: locked command is now working with payload false
* Fix: changing the webServer command does invoke a state update over mtqq now

## Version 0.8

* Support for fan at some models with property "fanSpeed" wit states "auto"|"low"|"medium"|"high". If no fan is available at thermostat, "fanSpeed" will always stay at "none"
* With MQTT parameter "logMcu" true|false raw commands from MCU will forwarded to MQTT. By default disabled/false
* IP address added in json state message
* Fix: Devices with cooling/heating function do not sent actualTemperature, actualFloorTemperature and schedules at initialization - the result was, that never a device state was reported to MQTT because the information was incomplete. The state will be send now, even not all information are available yet

## Version 0.7

* increased JSON buffer in KaClock.cpp to prevent parsing failure
* definition of NTP_SERVER in ThermostatBecaWifi.ino to set a NTP server near by
* state request via mqtt
* state record includes now IP address of thermostat and if webServer is Running or not

## Version 0.6

* initial version
