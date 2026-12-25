#pragma once
#include <stdint.h>
#include "Config.h"
#include "EmotionEngine.h"
#include "MiniGames.h"

struct TouchCallbacks {
    void (*onOpenMenu)(uint32_t nowMs);
    void (*onOpenGames)(uint32_t nowMs);
    void (*onMenuNext)(uint32_t nowMs);
    void (*onMenuPrev)(uint32_t nowMs);
    void (*onMenuSelect)(uint32_t nowMs);
    void (*onToggleWifi)();
    void (*onExitClock)();
};

class InputProvider {
public:
    InputProvider();

    void begin();
    void resetTouchState(bool currentlyPressed);
    void update(EmotionEngine& engine,
                MiniGames& games,
                bool menuOpen,
                bool clockActive,
                const TouchCallbacks& cb,
                uint32_t nowMs);

    void setTouchMode(TouchActionMode mode) { touchMode_ = mode; }
    TouchActionMode getTouchMode() const { return touchMode_; }

    void setImuMode(ImuMode mode);
    ImuMode getImuMode() const { return imuMode_; }
    bool isDeskModeActive() const;

    void setMpuBias(float bx, float by, float bz);
    bool calibrateMPU(float& outBx, float& outBy, float& outBz);

    bool isMpuPresent() const {
#ifdef TARGET_ESP32_C3
        return mpuPresent_;
#else
        return false;
#endif
    }

private:
    bool            simUpsideDown_;
    TouchActionMode touchMode_;
    ImuMode         imuMode_;

    void pollSerial(EmotionEngine& engine, MiniGames& games, const TouchCallbacks& cb, uint32_t nowMs);
    void printHelp() const;

#ifdef TARGET_ESP32_C3
    // Touch sensor / button state
    bool     lastTouchPressed_;
    bool     touchLongHandled_;
    bool     petHoldActive_;
    uint32_t touchDownMs_;
    uint32_t lastPetRefreshMs_;
    uint8_t  tapSeqCount_;
    uint32_t tapSeqReleaseMs_;

    // MPU-6050 IMU state
    bool     mpuPresent_;
    bool     mpuFilterInit_;
    float    biasX_;
    float    biasY_;
    float    biasZ_;
    float    smoothGx_;
    float    smoothGy_;
    float    smoothGz_;
    bool     wasTilted_;
    bool     isUpsideDown_;
    bool     effectiveDeskMode_;
    uint32_t stillSinceMs_;
    uint32_t movingSinceMs_;
    uint32_t upsideDownSinceMs_;
    uint32_t lastMpuPollMs_;
    uint32_t lastImuTapMs_;
    uint32_t shakeCooldownUntilMs_;
    uint32_t shakeWindowStartMs_;
    uint32_t lastShakeHitMs_;
    uint8_t  shakeHits_;
    uint8_t  mpuFailCount_;
    uint32_t nextMpuRetryMs_;

    void initMPU6050();
    bool readRawAccel(float& gx, float& gy, float& gz);
    bool ensureMpuReady(uint32_t nowMs);
    void pollTouch(EmotionEngine& engine,
                   MiniGames& games,
                   bool menuOpen,
                   bool clockActive,
                   const TouchCallbacks& cb,
                   uint32_t nowMs);
    void pollMPU6050(EmotionEngine& engine, uint32_t nowMs);
    void pollTiltForGame(MiniGames& games, uint32_t nowMs);
#endif
};
