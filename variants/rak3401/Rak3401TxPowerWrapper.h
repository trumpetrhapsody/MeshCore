#pragma once
#include <helpers/radiolib/CustomSX1262Wrapper.h>
#include "TxPowerPolicy.h"

// Only instantiated by the opt-in RAK3401 repeater target.
class Rak3401TxPowerWrapper : public CustomSX1262Wrapper {
  using Policy = RakTxPowerPolicy<RAK3401_TX_DERATE_MV, RAK3401_TX_RESTORE_MV,
                                  RAK3401_TX_ECONOMY_DBM, RAK3401_TX_RESTORE_MS>;
  static_assert(RAK3401_SLEEP_LOW_MV == 0 || RAK3401_SLEEP_LOW_MV < RAK3401_TX_DERATE_MV,
                "Sleep cutoff must be below TX derating threshold");
  Policy policy_;
  int8_t requested_ = LORA_TX_POWER;
  int8_t applied_ = LORA_TX_POWER;  // std_init() sets the default before any packet is sent
  uint32_t lastSample_ = 0;
  bool sampled_ = false;
  int16_t lastError_ = RADIOLIB_ERR_NONE;

  void sample(bool force) {
    const uint32_t now = millis();
    if (!force && sampled_ && uint32_t(now - lastSample_) < 500) return;
    const uint8_t reason = _board->getShutdownReason();
    policy_.update(now, _board->getBattMilliVolts(),
                   reason == SHUTDOWN_REASON_LOW_VOLTAGE || reason == SHUTDOWN_REASON_BOOT_PROTECT);
    sampled_ = true;
    lastSample_ = now;
  }
public:
  Rak3401TxPowerWrapper(CustomSX1262& radio, mesh::MainBoard& board)
    : CustomSX1262Wrapper(radio, board) {}

  // The repeater calls this on the concrete target wrapper. Keep the saved
  // preference unchanged and defer SPI changes until the next TX boundary.
  void setTxPower(int8_t dbm) { requested_ = dbm; }
  void setDerating(bool enabled) { policy_.setEnabled(enabled); }
  bool deratingEnabled() const { return policy_.enabled(); }
  int8_t requestedPower() const { return requested_; }
  int8_t effectivePower() const { return policy_.effectivePower(requested_); }
  int8_t appliedPower() const { return applied_; }
  int16_t lastPowerError() const { return lastError_; }

  void loop() override {
    sample(false);  // ADC only: never touch radio registers during RX or TX.
    CustomSX1262Wrapper::loop();
  }

  bool startSendRaw(const uint8_t* bytes, int len) override {
    sample(true);  // fresh battery reading at every TX boundary
    const int8_t target = effectivePower();
    if (target != applied_ || lastError_ != RADIOLIB_ERR_NONE) {
      idle();  // use the existing wrapper's RX/idle bookkeeping
      lastError_ = _radio->setOutputPower(target);
      if (lastError_ != RADIOLIB_ERR_NONE) {
        // Do not transmit at unknown power. Dispatcher handles the failed
        // packet and restores RX; the next packet retries the power setting.
        MESH_DEBUG_PRINTLN("RAK3401 TX power %d failed: %d", target, lastError_);
        return false;
      }
      applied_ = target;
    }
    return CustomSX1262Wrapper::startSendRaw(bytes, len);
  }
};
