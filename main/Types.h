#pragma once
#include <stdint.h>

// ============================================================================
// Fixed-Point Helpers (Q4: 1 pixel = 16 units)
// Keeps all animation math integer-only on ATmega328P while preserving
// sub-pixel smoothness during spring physics easing.
// ============================================================================
constexpr uint8_t FIXED_SHIFT = 4;
constexpr int16_t FIXED_ONE   = 1 << FIXED_SHIFT; // 16

constexpr int16_t toFixed(int16_t px) {
    return static_cast<int16_t>(px * FIXED_ONE);
}

inline int16_t toPx(int16_t fp) {
    return static_cast<int16_t>((fp >= 0 ? (fp + 8) : (fp - 8)) >> FIXED_SHIFT);
}

inline int16_t clampFixed(int16_t val, int16_t minVal, int16_t maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

// ============================================================================
// Emotion & Mode Identifiers
// ============================================================================
enum class EmotionID : uint8_t {
    IDLE = 0,
    HAPPY,
    ANGRY,
    SUS,
    LOVE,
    SURPRISED,
    DIZZY,
    SLEEPY,
    CRYING,
    WINK,
    SHY,
    HUNGRY,
    EATING,
    COUNT
};

enum class AppMode : uint8_t {
    FACE = 0,
    BITMAP,
    GAME_JUMP,
    GAME_REFLEX,
    GAME_FLAPPY,
    GAME_STACKER,
    GAME_BREAKOUT,
    GAME_SPACE,
    MENU,
    CLOCK_WEATHER
};

enum class TouchActionMode : uint8_t {
    CYCLE = 0,
    PET   = 1,
    BOOP  = 2
};

enum class ImuMode : uint8_t {
    AUTO   = 0,
    DESK   = 1,
    TRAVEL = 2
};

enum class BatteryState : uint8_t {
    NOT_PRESENT = 0,
    DISCHARGING = 1,
    CHARGING    = 2,
    FULL        = 3,
    LOW_BATTERY = 4
};

enum class SpecialAnim : uint8_t {
    NONE = 0,
    WATER_REMIND,
    WATER_DRINK,
    WAKE_YAWN,
    BATT_LOW,
    BATT_FULL,
    KARAOKE
};

struct RenderExtras {
    SpecialAnim specialAnim;
    uint16_t    specialElapsedMs;
    bool        pomodoroActive;
    bool        pomodoroIsBreak;
    uint32_t    pomodoroRemSec;
    uint8_t     pomodoroPct;
};

// ============================================================================
// Procedural Dual-Eye Rig Parameters & Spring Velocities
// Spatial fields use Q4 fixed-point (px * 16).
// Eyelid cover fields use 0..256 (0 = open, 256 = fully closed).
// ============================================================================
struct EyeParams {
    int16_t centerX;
    int16_t centerY;
    int16_t width;
    int16_t height;
    int16_t cornerRadius;
    int16_t pupilOffsetX;
    int16_t pupilOffsetY;
    int16_t topEyelidSlope;     // + = inward angry slope, - = outward droopy slope
    int16_t topEyelidCover;     // 0..256
    int16_t bottomEyelidCover;  // 0..256
};

struct EyePair {
    EyeParams left;
    EyeParams right;
};

struct EyeVelocity {
    int16_t centerX;
    int16_t centerY;
    int16_t width;
    int16_t height;
    int16_t cornerRadius;
    int16_t pupilOffsetX;
    int16_t pupilOffsetY;
    int16_t topEyelidSlope;
    int16_t topEyelidCover;
    int16_t bottomEyelidCover;
};

struct EyePairVel {
    EyeVelocity left;
    EyeVelocity right;
};
