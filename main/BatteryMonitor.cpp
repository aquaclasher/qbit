#include "BatteryMonitor.h"

#ifdef TARGET_ESP32_C3

#include <math.h>

BatteryMonitor::BatteryMonitor()
    : state_(BatteryState::NOT_PRESENT),
      calFactor_(1.0f),
      avgMv_(0),
      prevMedMv_(0),
      lastSampleMs_(0),
      loadChangeMs_(0),
      absentStreak_(0),
      medHead_(0),
      medCount_(0),
      histHead_(0),
      histCount_(0),
      fullAnchorMv_(0),
      fullSinceMs_(0) {
    memset(medBuf_, 0, sizeof(medBuf_));
    memset(histMv_, 0, sizeof(histMv_));
}

void BatteryMonitor::begin() {
    pinMode(BATTERY_ADC_PIN, INPUT); // Guarantee high-Z (no pull-up/down bias on 100k/100k divider)
    analogReadResolution(12);
    analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);
    lastSampleMs_ = 0;
}

void BatteryMonitor::setCalFactor(float factor) {
    if (!isfinite(factor)) return;
    if (factor < CAL_MIN) factor = CAL_MIN;
    if (factor > CAL_MAX) factor = CAL_MAX;
    calFactor_ = factor;
}

bool BatteryMonitor::calibrateToTargetMv(uint16_t targetMv, float& outFactor) {
    if (targetMv < 3000U || targetMv > 4350U) return false;

    uint16_t rawUnscaled = 0;
    uint16_t iqrMv       = 0;
    sampleRawUnscaledAdc(rawUnscaled, iqrMv, 64);
    if (rawUnscaled < 2400U || rawUnscaled > 4550U || iqrMv > 220U) {
        return false;
    }

    float newCal = static_cast<float>(targetMv) / static_cast<float>(rawUnscaled);
    if (newCal < CAL_MIN) newCal = CAL_MIN;
    if (newCal > CAL_MAX) newCal = CAL_MAX;
    calFactor_ = newCal;
    outFactor  = newCal;

    // Seed smoothed reading & state immediately so the user sees instant feedback
    resetTracking();
    medBuf_[0]    = targetMv;
    medHead_      = 1;
    medCount_     = 1;
    avgMv_        = targetMv;
    prevMedMv_    = targetMv;
    absentStreak_ = 0;
    pushHistory(targetMv);

    if (targetMv >= 4180U) {
        state_        = BatteryState::FULL;
        fullAnchorMv_ = targetMv;
        fullSinceMs_  = millis();
    } else if (targetMv <= 3350U) {
        state_ = BatteryState::LOW_BATTERY;
    } else {
        state_ = BatteryState::DISCHARGING;
    }
    lastSampleMs_ = millis();
    return true;
}

void BatteryMonitor::resetCalibration() {
    calFactor_ = 1.0f;
    resetTracking();
    lastSampleMs_ = 0;
}

void BatteryMonitor::notifyLoadChange(uint32_t nowMs) {
    loadChangeMs_ = nowMs;
}

void BatteryMonitor::resetTracking() {
    avgMv_        = 0;
    prevMedMv_    = 0;
    medHead_      = 0;
    medCount_     = 0;
    histHead_     = 0;
    histCount_    = 0;
    fullAnchorMv_ = 0;
    fullSinceMs_  = 0;
    memset(medBuf_, 0, sizeof(medBuf_));
    memset(histMv_, 0, sizeof(histMv_));
}

void BatteryMonitor::sampleRawUnscaledAdc(uint16_t& outUnscaledMv, uint16_t& outIqrMv, uint8_t sampleCount) const {
    if (sampleCount < 8)  sampleCount = 8;
    if (sampleCount > 64) sampleCount = 64;
    uint16_t samples[64];

    // Dummy settling reads for high-impedance 100k/100k + 100nF divider
    (void)analogReadMilliVolts(BATTERY_ADC_PIN);
    delayMicroseconds(250);
    (void)analogReadMilliVolts(BATTERY_ADC_PIN);
    delayMicroseconds(250);

    // Space reads across 8..16ms to average out OLED/Wi-Fi ripple and let SAR cap settle
    for (uint8_t i = 0; i < sampleCount; ++i) {
        int32_t  rawHalf = analogReadMilliVolts(BATTERY_ADC_PIN);
        uint32_t mv      = (rawHalf > 0) ? (static_cast<uint32_t>(rawHalf) * 2UL) : 0UL;
        if (mv > 65535UL) mv = 65535UL;
        samples[i] = static_cast<uint16_t>(mv);
        delayMicroseconds(250);
    }

    // Insertion sort (tiny N<=64, zero heap)
    for (uint8_t i = 1; i < sampleCount; ++i) {
        uint16_t key = samples[i];
        int8_t   j   = static_cast<int8_t>(i) - 1;
        while (j >= 0 && samples[j] > key) {
            samples[j + 1] = samples[j];
            --j;
        }
        samples[j + 1] = key;
    }

    // 25% trimmed mean over middle 50% rejects single-shot RF/contact spikes
    uint8_t lo  = static_cast<uint8_t>(sampleCount / 4U);
    uint8_t hi  = static_cast<uint8_t>(sampleCount - lo);
    uint8_t cnt = static_cast<uint8_t>(hi - lo);
    uint32_t sum = 0;
    for (uint8_t i = lo; i < hi; ++i) {
        sum += samples[i];
    }
    outUnscaledMv = static_cast<uint16_t>((sum + cnt / 2U) / cnt);
    outIqrMv      = (samples[hi - 1] >= samples[lo])
                        ? static_cast<uint16_t>(samples[hi - 1] - samples[lo])
                        : 0;
}

void BatteryMonitor::sampleAdc(uint16_t& outBattMv, uint16_t& outIqrMv) const {
    uint16_t rawUnscaled = 0;
    uint16_t rawIqr      = 0;
    sampleRawUnscaledAdc(rawUnscaled, rawIqr, 32);

    float scaledMv  = static_cast<float>(rawUnscaled) * calFactor_ + 0.5f;
    float scaledIqr = static_cast<float>(rawIqr) * calFactor_ + 0.5f;
    if (scaledMv > 65535.0f)  scaledMv  = 65535.0f;
    if (scaledIqr > 65535.0f) scaledIqr = 65535.0f;
    outBattMv = static_cast<uint16_t>(scaledMv);
    outIqrMv  = static_cast<uint16_t>(scaledIqr);
}

uint16_t BatteryMonitor::median3() const {
    if (medCount_ == 0) return 0;
    if (medCount_ == 1) return medBuf_[0];
    if (medCount_ == 2) return static_cast<uint16_t>((static_cast<uint32_t>(medBuf_[0]) + medBuf_[1] + 1UL) / 2UL);

    uint16_t a = medBuf_[0];
    uint16_t b = medBuf_[1];
    uint16_t c = medBuf_[2];
    if (a > b) { uint16_t t = a; a = b; b = t; }
    if (b > c) { uint16_t t = b; b = c; c = t; }
    if (a > b) { uint16_t t = a; a = b; b = t; }
    return b;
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

    uint16_t rawMv = 0;
    uint16_t iqrMv = 0;
    sampleAdc(rawMv, iqrMv);

    // Unwired / floating GPIO 0 check using robust IQR instead of min-max spread.
    // Once present, require 5 consecutive bad ticks (25s) before dropping to NOT_PRESENT
    // so brief breadboard wiggles hold the last valid reading cleanly.
    if (rawMv < 2400U || rawMv > 4550U || iqrMv > 220U) {
        if (state_ == BatteryState::NOT_PRESENT) {
            return;
        }
        if (++absentStreak_ >= 5U) {
            state_ = BatteryState::NOT_PRESENT;
            resetTracking();
        }
        return;
    }
    absentStreak_ = 0;

    // Push into 3-tick median ring to eliminate single-tick contact/RF outliers
    medBuf_[medHead_] = rawMv;
    medHead_ = static_cast<uint8_t>((medHead_ + 1U) % 3U);
    if (medCount_ < 3U) {
        ++medCount_;
    }
    uint16_t medMv = median3();

    if (avgMv_ == 0) {
        avgMv_     = medMv;
        prevMedMv_ = medMv;
        state_     = (avgMv_ <= 3350U) ? BatteryState::LOW_BATTERY : BatteryState::DISCHARGING;
    } else {
        avgMv_ = static_cast<uint16_t>((static_cast<uint32_t>(avgMv_) * 5UL + medMv + 3UL) / 6UL);
    }

    pushHistory(avgMv_);

    bool    loadGuarded  = (loadChangeMs_ != 0 && static_cast<uint32_t>(nowMs - loadChangeMs_) < LOAD_GUARD_MS);
    int32_t stepDeltaMv  = static_cast<int32_t>(medMv) - static_cast<int32_t>(prevMedMv_);
    int32_t trendDeltaMv = static_cast<int32_t>(avgMv_) - static_cast<int32_t>(oldestHistory());
    prevMedMv_ = medMv;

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

    // Rule 2: Charging (+65mV un-smoothed median jump outside Wi-Fi load guard, OR steady climb < 4.18V)
    if (!loadGuarded && stepDeltaMv >= 65) {
        state_ = BatteryState::CHARGING;
        return;
    }
    if (avgMv_ < 4180U && histCount_ >= 12U && trendDeltaMv >= 20) {
        state_ = BatteryState::CHARGING;
        return;
    }

    // Keep CHARGING latch until charger is unplugged (drop >= 55mV or downward 90s trend)
    if (state_ == BatteryState::CHARGING) {
        bool unpluggedDrop = (!loadGuarded && stepDeltaMv <= -55);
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
    if (state_ == BatteryState::FULL) return 100;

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
