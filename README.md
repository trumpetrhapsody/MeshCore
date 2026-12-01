# MeshCore room server and companion

[Fork overview and standard builds](https://github.com/trumpetrhapsody/MeshCore/tree/main) · [Official MeshCore firmware](https://meshcore.io/flasher)

Use one XIAO ESP32-S3 + Wio-SX1262 as both a room server and a companion radio for Home Assistant. The two roles have separate MeshCore identities and share the LoRa dispatcher and transmit queue. Keep a separate repeater for packet forwarding.

| PlatformIO target | Companion connection |
| --- | --- |
| `Xiao_S3_WIO_hybrid_room_companion_usb` | USB serial, the preferred option for Home Assistant. |
| `Xiao_S3_WIO_hybrid_room_companion_usb_wifi` | USB serial plus optional Wi-Fi/TCP with configured credentials. |

Build with `pio run -e <target>`. On `main`, the standard USB companion and room server targets are `Xiao_S3_WIO_companion_radio_usb` and `Xiao_S3_WIO_room_server`.

The room starts disabled. From a client that supports framed companion CLI commands, set `room.name`, `room.guest_password` and `room.admin_password`, then run `room.enabled 1` and `room.advert`. Use `room.status` to check it and `room.enabled 0` to turn off the room. The recent-post buffer defaults to 128 entries and is set at build time with `HYBRID_ROOM_POSTS`.

Both targets passed CI. Concurrent room traffic and Home Assistant polling still need hardware validation. Recent posts can be lost if power fails before the delayed history save.

[Successful USB and Wi-Fi builds](https://github.com/trumpetrhapsody/MeshCore/actions/runs/45288386862) · [Provisioning and hardware tests](docs/hybrid-room-companion.md)
