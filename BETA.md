# WThermostatBeca GMG — Beta & Pre-release Channel

> **Release Policy:** [`README.md`](README.md) always reflects the **latest stable release** only. All future beta builds (`vYYYY.MM.N-betaX-gmg`), UI/API previews, experimental changes, and testing instructions are documented exclusively on this page until promoted to a stable release.

## Current Beta Status

**There is currently no active beta release.**

The previous beta (`2026.12.1-beta1-gmg`) has been promoted to stable release **[`2026.12.1-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/tag/v2026.12.1-gmg)**:
* Use the stable documentation in [`README.md`](README.md).
* Review the full release notes in [`Changes.md`](Changes.md).
* Download official stable binaries from [Latest Releases](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/latest) (all pre-releases and archives are visible on [GitHub Releases](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases)).

---

## Versioning & Release Channels

| Channel | Git Tag Pattern | GitHub Flag | Where It Is Documented |
| :--- | :--- | :--- | :--- |
| **Stable** | `vYYYY.MM.N-gmg` (e.g. `v2026.12.1-gmg`) | Latest Release (`prerelease: false`) | [`README.md`](README.md), [`Changes.md`](Changes.md), [`Flashing.md`](Flashing.md) |
| **Beta / RC / Alpha** | `vYYYY.MM.N-betaX-gmg`, `-rcX-gmg`, `-alphaX-gmg` | Pre-release (`prerelease: true`, automated via [`.github/workflows/build.yml`](.github/workflows/build.yml)) | **This page (`BETA.md`)** & GitHub Release notes |

---

## How to Test Future Beta Builds Safely

When a new beta pre-release is published here:

1. **Verify integrity**: compare the downloaded `.bin` / `.bin.gz` SHA-256 hash against the `SHA256SUMS.txt` asset attached to the pre-release.
2. **Reboot before OTA**: open your device Web UI and click **Reboot** first to maximize free heap on the `1 MB` ESP8266.
3. **Upload compressed OTA image**: upload `wthermostat-<beta-version>.bin.gz` via `http://<device_ip>/firmware` (or use `wthermostat-minimal-<beta-version>.bin.gz` as an interim step if free heap is low).
4. **How to roll back cleanly**:
   * You can return to the latest stable `2026.12.x-gmg` build directly via `/firmware` (or via `wthermostat-minimal-*.bin.gz`).
   * To downgrade back to `1.22-fas` or `1.23.beta1-fas`, always follow the two-step procedure in [Flashing.md — Option 4](Flashing.md#option-4-ota-upgrade-from-122-fas--downgrade-via-wthermostat-minimal).
5. **Report beta feedback**: open an issue on [GitHub Issues](https://github.com/gabriele-mg/WThermostatBeca-gmg/issues) including the exact firmware version, thermostat model (`BHT-002-GxLW`, `BAC-002-ALW`, etc.), MCU ID from `/info`, and sanitized logs from `/logging_weblog` or MQTT (`tele/log`).

---

## Previous Beta History

| Beta Version | Date | Status | Highlights |
| :--- | :--- | :--- | :--- |
| `2026.12.1-beta1-gmg` | 2026-12-10 | Promoted to stable **[`2026.12.1-gmg`](https://github.com/gabriele-mg/WThermostatBeca-gmg/releases/tag/v2026.12.1-gmg)** | Modular Dark/Light Web UI (`/config`), 270° SVG rotary dial, HTTP JSON & Control API (`/api/state`, `/api/control`, `/api/hassdiscovery`), tabbed 24h timeline schedule editor with validation/rollback, WebLog controls, and fixed `/things/thermostat/schedules`. |
