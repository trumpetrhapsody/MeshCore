# RAK 1W repeater low-voltage recovery

Firmware v1.19.0-lvr.1 is based on upstream MeshCore v1.19.0 (a2921870).

[Fork overview and standard builds](https://github.com/trumpetrhapsody/MeshCore/tree/main) · [Official MeshCore firmware](https://meshcore.io/flasher)

Extend the uptime of a solar-powered RAK3401 + RAK13302 repeater by automatically reducing transmit power as battery voltage falls, entering protective sleep before brownout, and resuming operation when solar charging restores sufficient battery voltage.

## Operating sequence

| Battery voltage | Behavior |
| --- | --- |
| At or below 3.70 V | Limit TX to 13 dBm or the configured power, whichever is lower. |
| At or below 3.40 V | Enter protective sleep. |
| At or above 3.70 V during sleep | Reboot and resume repeater operation in economy mode. |
| At or above 3.85 V for 5 minutes | Restore configured TX power. |

## Low-voltage shutdown and recovery

The firmware shuts down the RF front end on IO3, sleeps the SX1262, and switches off the booster and peripheral rail on IO2. The nRF52 uses System ON sleep and checks the battery ADC every 30 seconds. Two consecutive readings at or above the recovery threshold trigger a normal reboot.

| Build flag | Default | Behavior |
| --- | --- | --- |
| `RAK3401_SLEEP_LOW_MV` | 3400 | Sleep after two low readings 500 ms apart. Boot also checks voltage before enabling the booster. Set to 0 to disable protection. |
| `RAK3401_SLEEP_RECOVERY_MV` | 3700 | Battery voltage required for automatic recovery. USB power also permits recovery. |

## Automatic TX derating

Only the RAK3401 repeater target enables this policy. The stored TX setting remains the upper limit; economy mode never raises it. RX gain, radio configuration, routing, identity, OTA and packet formats remain unchanged.

| Build flag | Default | Behavior |
| --- | --- | --- |
| `RAK3401_TX_DERATE_MV` | 3700 | Cap TX at or below this ADC voltage; 0 compiles out derating. |
| `RAK3401_TX_ECONOMY_DBM` | 13 | SX1262 TX cap (not amplified RF output). |
| `RAK3401_TX_RESTORE_MV` | 3850 | Restore configured TX after sustained recovery. |
| `RAK3401_TX_RESTORE_MS` | 300000 | Continuous recovery time in ms (5 minutes). |

Cold boot below the restoration threshold and low-voltage wake start in economy mode. Voltage is sampled periodically and immediately before TX. Power changes occur at the next TX boundary. Derating and protective sleep operate independently.

## Runtime commands

| Command | Function |
| --- | --- |
| `get tx` | Report configured TX power. |
| `set tx <dBm>` | Set configured TX power, which remains the upper limit. |
| `get pwrmgt.tx` | Report enabled status, configured power, next effective power, applied power and last radio error. |
| `set pwrmgt.tx on` | Enable automatic derating until reboot. |
| `set pwrmgt.tx off` | Disable automatic derating until reboot. |
| `get pwrmgt.bootmv` | Report battery voltage at boot. |
| `get pwrmgt.bootreason` | Report reset and shutdown reasons. |

## Build and downloads

Edit the flags in [the RAK3401 PlatformIO configuration](variants/rak3401/platformio.ini) and rebuild:

```sh
pio run -e RAK_3401_repeater
```

The identically named target on `main` is the standard repeater.

[Current branch firmware downloads (UF2 and Nordic DFU ZIP)](https://github.com/trumpetrhapsody/MeshCore/actions/workflows/build-rak1w-low-voltage.yml) · [Power management implementation details](docs/nrf52_power_management.md#rak3401--rak13302-1w-repeater-low-voltage-recovery) · [Upstream issue #1697](https://github.com/meshcore-dev/MeshCore/issues/1697) · [Upstream issue #3883](https://github.com/meshcore-dev/MeshCore/issues/3883)
