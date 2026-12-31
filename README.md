# Darkman Ariston eBUS MQTT Control

**v2026.12.4** · Fourth release in December 2026 · ESP32-C3 · ESP-IDF 5.5.3

The adapter decodes Ariston heating and domestic hot water (DHW) telegrams locally. It publishes measurements to MQTT and accepts named requests. Home Assistant can use the results without processing the raw bus traffic. No Node-RED flow or vendor cloud account is required for this path.

## Hardware and test coverage

I tested the underlying firmware on an **Ariston One Net 24** gas boiler with an **Ariston Cube S Net** controller and Home Assistant OS with MQTT. I purchased my [eBUS to WiFi Adapter Module V5.2 from Elecrow](https://www.elecrow.com/ebus-to-wifi-adapter-module-v5-2.html).

Other adapters based on the same project should work after adaptation. Verify the chip, bus interface, pin mapping, flash size and partition layout first. Only the ESP32-C3 internal eBUS build is covered here. The public build uses configurable topics and has passed host tests and compilation. It has not been separately flashed or endurance-tested on the boiler. Reset diagnostics are included. The cause of intermittent restarts remains under investigation.

## Install on a compatible adapter

1. Save your existing firmware recovery image, settings and command definitions privately. Check that you have a working USB recovery method. Keep the original boiler controls and safety functions in service.
2. Check the existing layout against [min_spiffs.csv](min_spiffs.csv). This build expects 4 MiB of flash, two 0x1E0000 application slots and a LittleFS partition. Check the board definitions in [src/CMakeLists.txt](src/CMakeLists.txt), including reset GPIO 20 and PWM GPIO 6.
3. For an existing compatible installation, download the application and checksum from [Releases](https://github.com/DarkmanPL/Darkman-Ariston-eBUS-MQTT-Control/releases). Verify with `sha256sum -c SHA256SUMS` in the download directory. Use **Firmware Update** on the adapter to upload the application. This restarts the adapter. The application image alone cannot provision a blank chip or replace a partition table.
4. Open the adapter at its LAN address. On first setup, connect to the factory access point `esp-eBus` and open `http://192.168.4.1/`. The upstream factory login is `admin` with AP password `ebusebus`. Change **AP Mode Password** and configure Wi-Fi immediately on an isolated network.
5. In **Configuration**, enable SNTP with a reachable time server. Check **Status** for time synchronization. Verify that eBUS address `ff` is free before enabling active requests. The Ariston reply and acknowledgement matching uses that address.
6. Enable **MQTT Enabled**. Enter the broker hostname alone in **MQTT Server** and use a dedicated MQTT user and password. Set **Root Topic** to `ebus/boiler` for the examples. Save the settings and verify the connection. A blank root uses a device-derived suffix. Choose a unique explicit root for each adapter.
7. For passive measurements, open **Commands**. Back up the current list with **Load from adapter** and **Save as file**. Merge any existing definitions you need to keep. Use **Load from file...** with [commands.json](examples/commands.json), then **Evaluate**, **Apply from editor** and **Save to storage**. Verify the 18 definitions under **Values** as traffic arrives. The firmware does not automatically format a failed or empty LittleFS volume. If saving fails, check the volume and restore a compatible filesystem before continuing.

The broker connection uses plain MQTT on port 1883. Keep the web UI and broker on a trusted isolated network. Restrict publish access to the request topic to trusted controllers. The upstream raw command handlers are still available. A client with request access can change boiler settings. Never expose these interfaces to the internet.

## Home Assistant

Connect the [MQTT integration](https://www.home-assistant.io/integrations/mqtt/) to the same broker. In its topic listener, subscribe to `ebus/boiler/#`. Expect `available` with `{"value":"online"}` and numeric JSON measurements when matching traffic arrives. Leave raw forwarding off (the default). Remove any old startup action that enables it. To turn it off, publish `{"id":"forward","enable":false}` to `ebus/boiler/request` without retention.

**Required automations for monitoring: none.** Use [home-assistant.yaml](examples/home-assistant.yaml) as a [package](https://www.home-assistant.io/docs/configuration/packages/) or merge its sections into your existing configuration. Replace the root throughout and give each additional adapter distinct unique IDs and script names. Validate the configuration before applying it. The sample defines pressure and flow temperature sensors and an optional manual pressure read. No automatic writes are installed. The supplied passive definitions disable discovery. Full climate and water heater controls require additional mappings.

| Goal | What to configure in Home Assistant |
| --- | --- |
| Monitor measurements | MQTT sensors only. Wait for fresh traffic after connecting. |
| Check connectivity | Optionally ping on startup and alert after sustained offline status. |
| Refresh diagnostic counters | Use a script or timer only for missing values. Serialize individual reads at least two seconds apart and skip offline periods. |
| Control a setting from a helper | Trigger on an explicit user change, validate limits, check availability, publish once, wait for the matching acknowledgement and verify fresh state. Stop on timeout. Prevent echoed state changes from triggering another write. |
| Timed DHW boost or schedules | Add a separate automation for your chosen policy and restore mode. Keep one controller responsible for each schedule. |

## Local state generation in v2026.12.4

Use the supplied passive command names without renaming them. The firmware combines those observations with the built-in decoder. It sends changed snapshots and repeats available snapshots about once per minute. It waits for the required observations after boot. When a measurement expires, the affected snapshot reports offline. Monitor the adapter's Last Will as well. A disconnected adapter cannot publish its own expiry message.

| Relative topic | Content |
| --- | --- |
| `climate/co` | JSON with availability, status code, flame, mode, action, current room temperature and observed setpoint |
| `water_heater/cwu` | JSON with availability, mode, measured tank temperature, active target and profile details |
| `state/season` | Off, Summer, Heating only or Winter |
| `state` | Device telemetry including reason, min_heap, largest, bus_drops and mqtt_errors |

Use the [Home Assistant example](examples/home-assistant.yaml) for read-only access. The combined topics report state. They do not accept commands. Keep your command validation, schedules and confirmation logic. Disable any former periodic publisher on these three topics only after you have verified the new messages. Use a single publisher per state topic.

Passive numeric samples are sent on change or on the next observation at least 60 seconds after publication. This does not invent a fresh observation for a silent register. Direct active responses can bypass suppression. Repeated receipt of an unchanging value may leave Home Assistant's last-changed time unchanged.

The public build uses one configured root and English strings. Existing customized installations can supply their own external `LocalProfile.hpp` following [DefaultProfile.hpp](include/DefaultProfile.hpp) and build with `idf.py -DARISTON_PROFILE=/absolute/path/to/profile build`. A nonempty stateRoot needs a trailing slash and moves only state subtopics and combined snapshots. Keep the profile outside the repository. The OTA application attached to this release does not include a private profile.

## MQTT reference

All topics below are relative to the configured root. Publish requests at QoS 0 with **retain false**. Never retain commands. Clear any old retained requests before connecting the adapter.

| Suffix | Payload or purpose |
| --- | --- |
| `available` | Retained JSON with `value` set to `online` or `offline` |
| `values/ari_flow`, `values/ari_return`, `values/ari_room` | Passive temperatures in °C from the command file |
| `values/ari_pressure`, `values/ari_pump_pwm`, `values/ari_fan_speed` | Pressure in bar, pump duty in percent and fan speed |
| `state/dhw_comfort`, `state/co_setting`, `state/room_setpoint` | Decoded settings in °C when observed |
| `request` | Send `{"id":"ari","op":"ping"}` for a check without bus activity |
| `ari/status` | Plain version string returned by ping |
| `ari/ack` | Plain key of a matching transmitted write. Verify the actual boiler state separately. |

Measurements use `{"value":1.4}`. Some include a UTC `measured_at` field. Selected diagnostic values are retained and may be stale. Forwarding raw telegrams disables the built-in Ariston decoder.

For a read, send `{"id":"ari","op":"read","key":"pressure","ts":NOW}`. Replace NOW with the current numeric Unix time in seconds at dispatch. The accepted age is at least −2 seconds and less than 10 seconds. For writes use `"op":"set"` with a supported key and numeric `value`. Check [Ariston.hpp](include/Ariston.hpp) for allowed keys, ranges and steps. Confirm the model-specific meaning with the controller before issuing any write. Invalid or stale requests can be silently ignored.

## Build and test

In an activated ESP-IDF 5.5.3 environment, start from a clean checkout.

```sh
idf.py set-target esp32c3
idf.py build
```

The OTA application is `build/esp-ebus.bin`. For the host test, use a C++17 compiler with assertions enabled.

```sh
c++ -std=c++17 -Iinclude test/ari.cpp -o ari-test
./ari-test
c++ -std=c++17 -Iinclude test/state.cpp -o state-test
./state-test
```

Look for `PASS 83` and `PASS state` respectively. This checks protocol examples, truncated frames, command boundaries and acknowledgement matching. It cannot verify wiring, network stability or appliance compatibility.

## Credits and license

Fork of [esp-ebus/esp-ebus-firmware](https://github.com/esp-ebus/esp-ebus-firmware/tree/da46318). Includes [yuhu-/ebus](https://github.com/yuhu-/ebus/tree/14869188cce168d96892d92fb5471cd4342e69a2) with local interrupt handling changes in BusFreeRtos.cpp and Request.cpp. See [LICENSE](LICENSE) and the [library license](lib/ebus-14869188cce168d96892d92fb5471cd4342e69a2/LICENSE).

The firmware was refined with AI assistance, including protocol analysis, diagnostics, tests and documentation. This independent project is unaffiliated with Ariston or Elecrow.
