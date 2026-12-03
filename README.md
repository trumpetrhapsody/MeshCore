# RAK 1W repeater low-voltage recovery

[Fork overview and standard builds](https://github.com/trumpetrhapsody/MeshCore/tree/main) · [Official MeshCore firmware](https://meshcore.io/flasher)

Keep a solar-powered RAK3401 + RAK13302 repeater from running into brownout as its single-cell Li-ion battery discharges. The firmware shuts down the RF front end on IO3, sleeps the SX1262, and switches off the booster and peripheral rail on IO2. The nRF52 uses System ON sleep and checks the battery ADC every 30 seconds. Two consecutive readings at or above the recovery threshold trigger a normal reboot.

| Build flag | Default | Behavior |
| --- | --- | --- |
| `RAK3401_SLEEP_LOW_MV` | `3400` | Experimental lower cutoff; sleep after two low readings 500 ms apart. Boot also checks voltage before enabling the booster. Set to `0` to disable protection. |
| `RAK3401_SLEEP_RECOVERY_MV` | `3700` | Battery voltage required for automatic recovery. USB power also permits recovery. |

Edit the flags in [the RAK3401 PlatformIO configuration](variants/rak3401/platformio.ini) and rebuild with `pio run -e RAK_3401_repeater`. The identically named target on `main` is the standard repeater. Use `get pwrmgt.bootreason` and `get pwrmgt.bootmv` to check recovery after reboot.

The earlier 3500 mV sleep-only UF2 and Nordic DFU ZIP passed CI. Sleep current, RF operation and automatic recovery still need a bench test on the physical board.

[Previous sleep-only build and rollback downloads](https://github.com/trumpetrhapsody/MeshCore/actions/runs/46759559379) · [Bench procedure](docs/nrf52_power_management.md#rak3401--rak13302-1w-repeater-low-voltage-recovery) · [Upstream brownout report](https://github.com/meshcore-dev/MeshCore/issues/3883)

## Automatic TX derating (experimental)

Only the RAK3401 repeater target enables this policy. The stored TX setting remains the upper limit; economy mode never raises it. RX gain, radio configuration, routing, identity, OTA and packet formats remain unchanged. No PA power-cycle or watchdog is added.

| Build flag | Default | Behavior |
| --- | --- | --- |
| `RAK3401_TX_DERATE_MV` | 3700 | Cap TX at or below this ADC voltage; 0 compiles out derating |
| `RAK3401_TX_ECONOMY_DBM` | 13 | SX1262 TX cap (not amplified RF output) |
| `RAK3401_TX_RESTORE_MV` | 3850 | Restore configured TX after sustained recovery |
| `RAK3401_TX_RESTORE_MS` | 300000 | Continuous recovery time in ms |

Cold boot below 3850 mV and low-voltage wake start in economy mode. Voltage is sampled periodically and immediately before TX. Power changes occur only at the next TX boundary. `get tx` still reports the configured power. `get pwrmgt.tx` reports enabled status, configured power, next effective power, applied power and last radio error. `set pwrmgt.tx off` and `set pwrmgt.tx on` toggle derating in RAM until reboot; disabling protection on a weak battery may cause brownout. Sleep remains independent. The shutdown and restoration thresholds are NOT validated on physical hardware. Check two-way communication at 13 dBm or lower on stock firmware before relying on remote access. Do not flash a roof-mounted node without a reliable physical recovery plan. Use stable power for DFU.

[Current branch CI and downloads](https://github.com/trumpetrhapsody/MeshCore/actions/workflows/build-rak1w-low-voltage.yml). Host policy and mocked wrapper tests run before firmware compilation. They cannot demonstrate RF link margin, brownout immunity or hardware wake. See [upstream issue #1697](https://github.com/meshcore-dev/MeshCore/issues/1697) and [#3883](https://github.com/meshcore-dev/MeshCore/issues/3883).
