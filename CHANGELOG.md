## v2026.12.3 — December 2026, release 3

First public Darkman build for the ESP32-C3 internal eBUS adapter.

- Decode Ariston telegrams on the adapter and publish measurements under a configurable MQTT root.
- Import 18 passive command definitions and use the included Home Assistant package for monitoring.
- Request named reads and validated writes with a short timestamp window.
- Report reset reason, heap, queue drops and MQTT errors. Preserve the filesystem if mounting fails.
- Use English `measured_at` timestamps where available. Update existing consumers to use the configured root and the new field name.

Test setup included an Ariston One Net 24, Cube S Net and Elecrow V5.2. The public variant passed 83 host cases and an ESP-IDF 5.5.3 build. It has not been separately validated on hardware. Intermittent resets remain under investigation.

The attached binary is an OTA application for a matching 4 MiB partition layout. Verify SHA256SUMS and review the README before installation. Back up your configuration first.
