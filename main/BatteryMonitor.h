#pragma once

#include <Arduino.h>
#include "Config.h"
#include "Types.h"

#ifdef TARGET_ESP32_C3

// Optional 100k/100k voltage-divider + 100nF filter cap battery monitor on BATTERY_ADC_PIN (GPIO 0).
// Safely self-disables (BatteryState::NOT_PRESENT) when the divider / TP4056 is
// not wired, so firmware behavior is identical with or without power hardware.
class BatteryMonitor {
public:
    BatteryMonitor();

    void begin();
    void notifyLoadChange(uint32_t nowMs);
    void update(uint32_t nowMs);

    void  setCalFactor(float factor);
    float getCalFactor() const { return calFactor_; }
    bool  calibrateToTargetMv(uint16_t targetMv, float& outFactor);
    void  resetCalibration();

    bool         isPresent() const { return state_ != BatteryState::NOT_PRESENT; }
    BatteryState getState() const { return state_; }
    const char*  getStateLabel() const;
    uint16_t     getVoltageMv() const { return avgMv_; }
    uint8_t      getPercent() const;

private:
    static constexpr uint8_t  HIST_LEN         = 18;     // 18 * 5s = 90s trend window
    static constexpr uint32_t SAMPLE_PERIOD_MS = 5000UL;
    static constexpr uint32_t LOAD_GUARD_MS    = 15000UL;
    static constexpr uint32_t FULL_HOLD_MS     = 600000UL; // 10 min flat >= 4.18V
    static constexpr float    CAL_MIN          = 0.85f;
    static constexpr float    CAL_MAX          = 1.20f;

    BatteryState state_;
    float        calFactor_;
    uint16_t     avgMv_;
    uint16_t     prevMedMv_;
    uint32_t     lastSampleMs_;
    uint32_t     loadChangeMs_;
    uint8_t      absentStreak_;

    uint16_t     medBuf_[3];
    uint8_t      medHead_;
    uint8_t      medCount_;

    uint16_t     histMv_[HIST_LEN];
    uint8_t      histHead_;
    uint8_t      histCount_;

    uint16_t     fullAnchorMv_;
    uint32_t     fullSinceMs_;

    void     sampleRawUnscaledAdc(uint16_t& outUnscaledMv, uint16_t& outIqrMv, uint8_t sampleCount) const;
    void     sampleAdc(uint16_t& outBattMv, uint16_t& outIqrMv) const;
    uint16_t median3() const;
    void     pushHistory(uint16_t mv);
    uint16_t oldestHistory() const;
    void     resetTracking();
};

#endif
