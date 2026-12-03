#pragma once
#include <stdint.h>

// Pure policy, shared by firmware and host tests. All voltages are ADC mV.
template <uint16_t EnterMv, uint16_t RestoreMv, int8_t CapDbm,
          uint32_t RestoreMs = 300000, uint32_t MaxSampleGapMs = 5000>
class RakTxPowerPolicy {
  static_assert(EnterMv >= 3000 && RestoreMv > EnterMv && RestoreMv <= 4200,
                "Invalid TX derating thresholds");
  static_assert(CapDbm >= -9 && CapDbm <= 22, "Invalid SX1262 power cap");
  static_assert(RestoreMs > 0 && MaxSampleGapMs > 0, "Invalid TX timing");
  bool initialized_ = false, economy_ = true, enabled_ = true, timing_ = false;
  uint32_t highSince_ = 0, lastSample_ = 0;
public:
  void update(uint32_t now, uint16_t mv, bool recoveryBoot = false) {
    const bool valid = mv > 1000 && mv <= 4300;
    if (!initialized_) {
      initialized_ = true;
      economy_ = recoveryBoot || !valid || mv < RestoreMv;
    }
    if (!valid || mv <= EnterMv) {
      economy_ = true;
      timing_ = false;
    } else if (economy_) {
      if (mv < RestoreMv) {
        timing_ = false;
      } else {
        if (!timing_ || uint32_t(now - lastSample_) > MaxSampleGapMs) {
          highSince_ = now;
          timing_ = true;
        }
        if (uint32_t(now - highSince_) >= RestoreMs) {
          economy_ = false;
          timing_ = false;
        }
      }
    }
    lastSample_ = now;
  }
  void setEnabled(bool enabled) { enabled_ = enabled; }
  bool enabled() const { return enabled_; }
  bool economy() const { return economy_; }
  int8_t effectivePower(int8_t requested) const {
    // Never increase the request. MeshCore validates -9..30; the SX1262
    // supports -9..22. Preserve smaller values rather than silently raising them.
    const int8_t bounded = requested > 22 ? 22 : requested;
    return enabled_ && economy_ && bounded > CapDbm ? CapDbm : bounded;
  }
};
