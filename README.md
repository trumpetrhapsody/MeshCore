# RAK 1W repeater low-voltage recovery

[Fork overview and standard builds](https://github.com/trumpetrhapsody/MeshCore/tree/main) · [Official MeshCore firmware](https://meshcore.io/flasher)

Keep a solar-powered RAK3401 + RAK13302 repeater from running into brownout as its single-cell Li-ion battery discharges. The firmware shuts down the RF front end on IO3, sleeps the SX1262, and switches off the booster and peripheral rail on IO2. The nRF52 uses System ON sleep and checks the battery ADC every 30 seconds. Two consecutive readings at or above the recovery threshold trigger a normal reboot.

| Build flag | Default | Behavior |
| --- | --- | --- |
| `RAK3401_SLEEP_LOW_MV` | `3500` | Sleep after two low readings 500 ms apart. Boot also checks voltage before enabling the booster. Set to `0` to disable protection. |
| `RAK3401_SLEEP_RECOVERY_MV` | `3700` | Battery voltage required for automatic recovery. USB power also permits recovery. |

Edit the flags in [the RAK3401 PlatformIO configuration](variants/rak3401/platformio.ini) and rebuild with `pio run -e RAK_3401_repeater`. The identically named target on `main` is the standard repeater. Use `get pwrmgt.bootreason` and `get pwrmgt.bootmv` to check recovery after reboot.

The UF2 and Nordic DFU ZIP passed CI. Sleep current, RF operation and automatic recovery still need a bench test on the physical board.

[Successful build and downloads](https://github.com/trumpetrhapsody/MeshCore/actions/runs/46759559379) · [Bench procedure](docs/nrf52_power_management.md#rak3401--rak13302-1w-repeater-low-voltage-recovery) · [Upstream brownout report](https://github.com/meshcore-dev/MeshCore/issues/3883)
