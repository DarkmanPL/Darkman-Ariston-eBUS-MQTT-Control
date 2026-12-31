## v2026.12.4 — December 2026, release 4

- Generate heating, domestic hot water and season state on ESP32-C3. Publish changed state and a 60-second heartbeat. No Home Assistant timer is required to assemble these messages.
- Suppress duplicate measurements until the next eligible observation. Keep explicit active responses and retain selected diagnostics.
- Update the adapter's pressure, fan and pump readings from supported alternate frames and direct queries.
- Increase the callback queue from 8 to 32 entries and enqueue measurement publications separately from bus handling.
- Add Home Assistant examples for reset reason, dropped events, MQTT errors and memory.

Validated with 83 protocol cases, new state and cache tests, and two ESP-IDF 5.5.3 builds. The localized build was tested on the adapter. The downloadable application uses English strings and the configured root. Check the README before migrating customized MQTT topics.

Known limitations include a short observation period, initial MQTT publish failures observed during startup and no guarantee of uninterrupted bus power. Brownout protection remains enabled. Verify SHA256SUMS before OTA and keep a recovery copy.

## v2026.12.3 — December 2026, release 3

First public Darkman build for the ESP32-C3 internal eBUS adapter.

- Decode Ariston telegrams on the adapter and publish measurements under a configurable MQTT root.
- Import 18 passive command definitions and use the included Home Assistant package for monitoring.
- Request named reads and validated writes with a short timestamp window.
- Report reset reason, heap, queue drops and MQTT errors. Preserve the filesystem if mounting fails.
- Use English `measured_at` timestamps where available. Update existing consumers to use the configured root and the new field name.

Test setup included an Ariston One Net 24, Cube S Net and Elecrow V5.2. The public variant passed 83 host cases and an ESP-IDF 5.5.3 build. It has not been separately validated on hardware. Intermittent resets remain under investigation.

The attached binary is an OTA application for a matching 4 MiB partition layout. Verify SHA256SUMS and review the README before installation. Back up your configuration first.
