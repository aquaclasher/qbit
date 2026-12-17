#include "BatteryMonitor.h"

#ifdef TARGET_ESP32_C3

BatteryMonitor::BatteryMonitor()
    : state_(BatteryState::NOT_PRESENT),
      avgMv_(0),
      prevSampleMv_(0),
      lastSampleMs_(0),
      loadChangeMs_(0),
      absentStreak_(0),
      histHead_(0),
      histCount_(0),
      fullAnchorMv_(0),
      fullSinceMs_(0) {
    memset(histMv_, 0, sizeof(histMv_));
}

void BatteryMonitor::begin() {
    analogReadResolution(12);
    analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);
    lastSampleMs_ = 0;
}

void BatteryMonitor::notifyLoadChange(uint32_t nowMs) {
    loadChangeMs_ = nowMs;
}

void BatteryMonitor::resetTracking() {
    avgMv_        = 0;
    prevSampleMv_ = 0;
    histHead_     = 0;
    histCount_    = 0;
    fullAnchorMv_ = 0;
    fullSinceMs_  = 0;
    memset(histMv_, 0, sizeof(histMv_));
}

void BatteryMonitor::sampleAdc(uint16_t& outBattMv, uint16_t& outSpreadMv) const {
    constexpr uint8_t SAMPLES = 40;
    uint32_t sum   = 0;
    uint16_t minMv = 0xFFFF;
    uint16_t maxMv = 0;

    for (uint8_t i = 0; i < SAMPLES; ++i) {
        int32_t  rawHalf = analogReadMilliVolts(BATTERY_ADC_PIN);
        uint32_t mv      = (rawHalf > 0) ? (static_cast<uint32_t>(rawHalf) * 2UL) : 0UL;
        if (mv > 65535UL) mv = 65535UL;
        uint16_t mv16 = static_cast<uint16_t>(mv);
        sum += mv16;
        if (mv16 < minMv) minMv = mv16;
        if (mv16 > maxMv) maxMv = mv16;
    }

    outBattMv   = static_cast<uint16_t>(sum / SAMPLES);
    outSpreadMv = (maxMv >= minMv) ? static_cast<uint16_t>(maxMv - minMv) : 0;
}

void BatteryMonitor::pushHistory(uint16_t mv) {
    histMv_[histHead_] = mv;
    histHead_ = static_cast<uint8_t>((histHead_ + 1U) % HIST_LEN);
    if (histCount_ < HIST_LEN) {
        ++histCount_;
    }
}

uint16_t BatteryMonitor::oldestHistory() const {
    if (histCount_ == 0) return avgMv_;
    if (histCount_ < HIST_LEN) return histMv_[0];
    return histMv_[histHead_];
}

void BatteryMonitor::update(uint32_t nowMs) {
    if (lastSampleMs_ != 0 && static_cast<uint32_t>(nowMs - lastSampleMs_) < SAMPLE_PERIOD_MS) {
        return;
    }
    lastSampleMs_ = nowMs;

    uint16_t rawMv    = 0;
    uint16_t spreadMv = 0;
    sampleAdc(rawMv, spreadMv);

    // Unwired / floating GPIO 0 safety check: real LiPo behind 100k/100k stays 2.60V..4.60V
    // with narrow RF-averaged spread; floating ADC pins droop near 0V, rail high, or swing wildly.
    if (rawMv < 2600U || rawMv > 4600U || spreadMv > 180U) {
        if (state_ == BatteryState::NOT_PRESENT || ++absentStreak_ >= 2U) {
            state_ = BatteryState::NOT_PRESENT;
            resetTracking();
        }
        return;
    }
    absentStreak_ = 0;

    if (avgMv_ == 0) {
        avgMv_        = rawMv;
        prevSampleMv_ = rawMv;
        state_        = (avgMv_ <= 3350U) ? BatteryState::LOW_BATTERY : BatteryState::DISCHARGING;
    } else {
        prevSampleMv_ = avgMv_;
        avgMv_        = static_cast<uint16_t>((static_cast<uint32_t>(avgMv_) * 3UL + rawMv + 2UL) / 4UL);
    }

    pushHistory(avgMv_);

    bool loadGuarded = (loadChangeMs_ != 0 && static_cast<uint32_t>(nowMs - loadChangeMs_) < LOAD_GUARD_MS);
    int32_t stepDeltaMv  = static_cast<int32_t>(avgMv_) - static_cast<int32_t>(prevSampleMv_);
    int32_t trendDeltaMv = static_cast<int32_t>(avgMv_) - static_cast<int32_t>(oldestHistory());

    // Rule 1: About to die (<= 3.35V)
    if (avgMv_ <= 3350U) {
        state_       = BatteryState::LOW_BATTERY;
        fullSinceMs_ = 0;
        return;
    }

    // Rule 3: Done charging (>= 4.18V and flat +/-15mV for 10+ minutes)
    if (avgMv_ >= 4180U) {
        if (fullSinceMs_ == 0) {
            fullAnchorMv_ = avgMv_;
            fullSinceMs_  = nowMs;
        } else {
            int32_t drift = static_cast<int32_t>(avgMv_) - static_cast<int32_t>(fullAnchorMv_);
            if (drift < -15 || drift > 15) {
                fullAnchorMv_ = avgMv_;
                fullSinceMs_  = nowMs;
            } else if (static_cast<uint32_t>(nowMs - fullSinceMs_) >= FULL_HOLD_MS) {
                state_ = BatteryState::FULL;
                return;
            }
        }
    } else {
        fullSinceMs_ = 0;
    }

    // Rule 2: Charging (+90mV plug-in jump outside Wi-Fi load guard, OR steady climb < 4.18V)
    if (!loadGuarded && stepDeltaMv >= 90) {
        state_ = BatteryState::CHARGING;
        return;
    }
    if (avgMv_ < 4180U && histCount_ >= 12U && trendDeltaMv >= 20) {
        state_ = BatteryState::CHARGING;
        return;
    }

    // Keep CHARGING latch until charger is unplugged (drop >= 60mV or downward 90s trend)
    if (state_ == BatteryState::CHARGING) {
        bool unpluggedDrop = (!loadGuarded && stepDeltaMv <= -60);
        bool downwardTrend = (histCount_ >= 12U && trendDeltaMv <= -20);
        if (!unpluggedDrop && !downwardTrend) {
            return;
        }
    }

    // Rule 4: Discharging (3.36V..4.17V flat or slowly dropping)
    state_ = BatteryState::DISCHARGING;
}

const char* BatteryMonitor::getStateLabel() const {
    switch (state_) {
        case BatteryState::NOT_PRESENT: return "Not Wired";
        case BatteryState::DISCHARGING: return "On Battery";
        case BatteryState::CHARGING:    return "Charging";
        case BatteryState::FULL:        return "Full";
        case BatteryState::LOW_BATTERY: return "Low Battery";
        default:                        return "Unknown";
    }
}

uint8_t BatteryMonitor::getPercent() const {
    if (state_ == BatteryState::NOT_PRESENT) return 0;

    static constexpr uint16_t VOLT_PTS[] = { 3300, 3500, 3650, 3750, 3850, 3980, 4100, 4200 };
    static constexpr uint8_t  PCT_PTS[]  = {    0,    8,   20,   35,   55,   75,   90,  100 };
    constexpr uint8_t N = sizeof(VOLT_PTS) / sizeof(VOLT_PTS[0]);

    if (avgMv_ <= VOLT_PTS[0]) return PCT_PTS[0];
    if (avgMv_ >= VOLT_PTS[N - 1]) return PCT_PTS[N - 1];

    for (uint8_t i = 1; i < N; ++i) {
        if (avgMv_ <= VOLT_PTS[i]) {
            uint16_t v0 = VOLT_PTS[i - 1];
            uint16_t v1 = VOLT_PTS[i];
            uint8_t  p0 = PCT_PTS[i - 1];
            uint8_t  p1 = PCT_PTS[i];
            return static_cast<uint8_t>(
                p0 + (static_cast<uint32_t>(avgMv_ - v0) * (p1 - p0)) / (v1 - v0));
        }
    }
    return 100;
}

#endif
