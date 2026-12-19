#pragma once
#include <U8g2lib.h>
#include "Config.h"
#include "Types.h"

class EyeRenderer {
public:
    explicit EyeRenderer(U8G2& display);

    void render(const EyePair& eyes,
                const EyeParams& mouth,
                EmotionID emotion,
                uint16_t animPhaseMs,
                const char* bannerText = nullptr,
                bool winkClosed = false,
                uint16_t bannerElapsedMs = 1000,
                uint16_t bannerRemainingMs = 1000,
                bool bannerOnRight = false,
                const RenderExtras* extras = nullptr);

    void setContrast(uint8_t value);
    void setFlip(bool flipped);
    void renderOtaProgress(uint8_t percent, const char* title);
    void renderBitmap(const uint8_t* xbm1024);
    U8G2& getDisplay() { return display_; }

private:
    U8G2& display_;

    void drawSingleEye(const EyeParams& eye,
                       bool isLeft,
                       EmotionID emotion,
                       uint16_t animPhaseMs,
                       bool winkClosed,
                       bool skipCatchlight = false);

    void drawStandardEye(const EyeParams& eye, bool isLeft, EmotionID emotion, bool skipCatchlight = false);
    void drawHappyEye(const EyeParams& eye);
    void drawHeartEye(const EyeParams& eye, uint16_t animPhaseMs);
    void drawDizzyEye(const EyeParams& eye, bool isLeft, uint16_t animPhaseMs);
    void drawMouth(const EyeParams& mouth, EmotionID emotion, uint16_t animPhaseMs, bool isTalking);
    void drawMoodParticles(const EyePair& eyes, EmotionID emotion, uint16_t animPhaseMs);
    void drawSleepyParticles(const EyeParams& rightEye, uint16_t animPhaseMs);
    void drawCryingTears(const EyePair& eyes, uint16_t animPhaseMs);
    void drawShyBlush(const EyePair& eyes, uint16_t animPhaseMs);
    void drawMiniHeart(int16_t cx, int16_t cy);
    void drawCookie(int16_t cx, int16_t cy, int16_t r);
    void drawTinyZ(int16_t x, int16_t y, uint8_t size);
    void drawPomodoroInEyes(const EyePair& eyes, const RenderExtras& ex, uint16_t animPhaseMs);
    void drawWaterGlass(uint16_t elapsedMs, bool drinking);
    void drawYawnMouth(const EyeParams& mouth, uint16_t elapsedMs);
    void drawSingingMouth(const EyeParams& mouth, uint16_t animPhaseMs);
    void drawKaraokeOverlay(uint16_t animPhaseMs);
    void drawMusicNote(int16_t x, int16_t y, bool beamed);
    void drawBatteryBuddy(uint16_t elapsedMs, bool isFull);
    void drawBanner(const char* bannerText,
                    uint16_t elapsedMs,
                    uint16_t remainingMs,
                    bool dockRight);
};
