# RAK 1W repeater BTHome telemetry

Firmware v1.19.0-bthome.1 is based on upstream MeshCore v1.19.0 (a2921870).

[Fork overview and standard builds](https://github.com/trumpetrhapsody/MeshCore/tree/main) · [Official MeshCore firmware](https://meshcore.io/flasher)

Keep the RAK3401 + RAK13302 operating as a MeshCore repeater while sending battery voltage and internal MCU temperature to Home Assistant. The firmware sends short BTHome BLE advertising bursts, which Home Assistant receives through a Bluetooth adapter or proxy. A startup guard skips BLE after an interrupted BLE startup so the repeater can still start.

| Repeater command | Behavior |
| --- | --- |
| `bthome status` | Show saved settings and current BLE state. |
| `bthome on`, then `reboot` | Enable telemetry. It defaults to off on a clean install. |
| `bthome interval 10` | Set the interval in minutes. The default is 10 and the range is 1–1440. |
| `bthome off`, then `reboot` | Stop broadcasts immediately and unload BLE on reboot. |
| `start ota` | Start Nordic BLE DFU. The firmware transfer requires Bluetooth range. |

The [PlatformIO target](variants/rak3401/platformio.ini) defaults to a 5-second advertising burst and a 250 ms advertising interval.

Build with `pio run -e RAK_3401_repeater_bthome`. The standard target on `main` is `RAK_3401_repeater`. Use `firmware.uf2` for the USB bootloader or `firmware.zip` for Nordic BLE DFU.

[Firmware downloads](https://github.com/trumpetrhapsody/MeshCore/actions/workflows/build-rak1w-bthome.yml) · [Setup and OTA details](docs/rak1w-bthome.md)
