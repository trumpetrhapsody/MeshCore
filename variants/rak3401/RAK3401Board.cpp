#include <Arduino.h>
#include <Wire.h>

#include "RAK3401Board.h"
#include "OnboardRadioSleep.h"

#ifdef NRF52_POWER_MANAGEMENT
#ifdef RAK3401_SLEEP_LOW_MV
static_assert(RAK3401_SLEEP_LOW_MV == 0 ||
              (RAK3401_SLEEP_LOW_MV > 1000 &&
               RAK3401_SLEEP_RECOVERY_MV > RAK3401_SLEEP_LOW_MV &&
               RAK3401_SLEEP_RECOVERY_MV <= 4200),
              "Invalid RAK3401 low-voltage sleep and recovery settings");
static constexpr PowerMgtConfig power_config = {0, 0, RAK3401_SLEEP_LOW_MV};
#else
static constexpr PowerMgtConfig power_config = {
  PWRMGT_LPCOMP_AIN, PWRMGT_LPCOMP_REFSEL, PWRMGT_VOLTAGE_BOOTLOCK
};
#endif

void RAK3401Board::initiateShutdown(uint8_t reason) {
  // Disable SKY66122 FEM (CSD+CPS LOW = shutdown, <1 uA)
  digitalWrite(SX126X_POWER_EN, LOW);

#ifdef RAK3401_SLEEP_LOW_MV
  // The SX1262 and optional peripherals are still available on the runtime
  // path. The boot path has never enabled the switched rail or started them.
  if (reason == SHUTDOWN_REASON_LOW_VOLTAGE) {
    shutdownPeripherals();
  }
  digitalWrite(PIN_3V3_EN, LOW);
  recordShutdownReason(reason);

  // Arduino delay blocks this FreeRTOS task and lets the idle task sleep the
  // CPU in System ON. Sample the ADC instead of waiting for a comparator edge:
  // battery rebound may already have crossed a fixed LPCOMP threshold.
  uint8_t recovery_samples = 0;
  while (recovery_samples < 2 && !isExternalPowered()) {
    delay(30000);
    const uint16_t mv = getBattMilliVolts();
    if (mv >= RAK3401_SLEEP_RECOVERY_MV && mv <= 4300) {
      ++recovery_samples;
    } else {
      recovery_samples = 0;
    }
  }
  reboot();
#else
  // Disable 3V3 switched peripherals and 5V boost
  digitalWrite(PIN_3V3_EN, LOW);

  if (reason == SHUTDOWN_REASON_LOW_VOLTAGE ||
      reason == SHUTDOWN_REASON_BOOT_PROTECT) {
    configureVoltageWake(power_config.lpcomp_ain_channel, power_config.lpcomp_refsel);
  }

  enterSystemOff(reason);
#endif
}
#endif

void RAK3401Board::begin() {
  NRF52BoardDCDC::begin();
  // Voltage protection can enter SYSTEMOFF before radio_init() is reached.
  rak3401::sleepOnboardRadio();
  pinMode(PIN_VBAT_READ, INPUT);
#ifdef PIN_USER_BTN
  pinMode(PIN_USER_BTN, INPUT_PULLUP);
#endif

#ifdef PIN_USER_BTN_ANA
  pinMode(PIN_USER_BTN_ANA, INPUT_PULLUP);
#endif

#if defined(PIN_BOARD_SDA) && defined(PIN_BOARD_SCL)
  Wire.setPins(PIN_BOARD_SDA, PIN_BOARD_SCL);
#endif

  Wire.begin();

  pinMode(SX126X_POWER_EN, OUTPUT);
  digitalWrite(SX126X_POWER_EN, LOW);
#ifdef RAK3401_SLEEP_LOW_MV
  checkBootVoltage(&power_config);
#endif

  // PIN_3V3_EN (WB_IO2, P1.02) controls the 3V3_S switched peripheral rail
  // AND the 5V boost regulator (U5) on the RAK13302 that powers the SKY66122 PA.
  // Must stay HIGH during radio operation — do not toggle for power saving.
  pinMode(PIN_3V3_EN, OUTPUT);
  digitalWrite(PIN_3V3_EN, HIGH);

  // Enable SKY66122-11 FEM on the RAK13302 module.
  // CSD and CPS are tied together on the RAK13302 PCB, routed to IO3 (P0.21).
  // HIGH = FEM active (LNA for RX, PA path available for TX).
  // TX/RX switching (CTX) is handled by SX1262 DIO2 via SetDIO2AsRfSwitchCtrl.
#if defined(NRF52_POWER_MANAGEMENT) && !defined(RAK3401_SLEEP_LOW_MV)
  checkBootVoltage(&power_config);
#endif
  digitalWrite(SX126X_POWER_EN, HIGH);
  delay(1);  // SKY66122 turn-on settling time (tON = 3us typ)
}

#if defined(RAK3401_SLEEP_LOW_MV) && RAK3401_SLEEP_LOW_MV > 0
void RAK3401Board::loop() {
  static uint32_t last_sample_ms = 0;
  static uint8_t low_samples = 0;
  const uint32_t now = millis();
  if (now - last_sample_ms < 500) return;
  last_sample_ms = now;

  const uint16_t voltage = getBattMilliVolts();
  if (isExternalPowered() || voltage <= 1000 || voltage > RAK3401_SLEEP_LOW_MV) {
    low_samples = 0;
    return;
  }

  if (++low_samples == 2) {
    initiateShutdown(SHUTDOWN_REASON_LOW_VOLTAGE);
  }
}
#endif
