#pragma once
#include <stdint.h>
#include <U8g2lib.h>
#include "Config.h"

/**
 * New User Experience: First-Boot Intro Sequence & Interactive Top-Touch Tutorial.
 *
 * Persists completion in isolated NVS namespace "mochitut" (key "done").
 *  - Act 1 (BOOT_SPARK -> BOOT_AWAKEN -> BOOT_GREET): automatic ~5.6s cinematic
 *  - Act 2 (STEP_TAP1 -> STEP_HOLD -> STEP_TAP2 -> STEP_TAP4 -> STEP_MENU_TIP):
 *    animated UP arrow pointing straight at the top-mounted TTP223 touch pad,
 *    with QBit gazing up and celebrating every completed gesture.
 *  - Safety: 45s inactivity timeout and 8s skip-hold exit cleanly to Face.
 */
class TutorialEngine {
public:
    TutorialEngine();

    void begin(uint32_t nowMs, const char* botName);
    void start(uint32_t nowMs, const char* botName);
    void armFirstBoot();

    bool isActive() const { return active_; }
    bool consumeJustFinished();

    void updateTouch(bool rawPressed, uint32_t nowMs);
    void updateAndRender(U8G2& display, uint32_t nowMs);

private:
    enum class Stage : uint8_t {
        IDLE = 0,
        BOOT_SPARK,
        BOOT_AWAKEN,
        BOOT_GREET,
        STEP_TAP1,
        STEP_HOLD,
        STEP_TAP2,
        STEP_TAP4,
        STEP_MENU_TIP,
        CELEB,
        DONE_CELEB
    };

    bool     active_;
    bool     justFinished_;
    Stage    stage_;
    Stage    nextStage_;
    uint32_t stageStartMs_;
    uint32_t lastActivityMs_;
    uint32_t celebDurationMs_;
    char     celebTitle_[20];
    char     botName_[16];
    uint8_t  celebStyle_; // 0=happy, 1=hearts, 2=wink, 3=stars

    // Self-contained debounced touch gesture state
    bool     waitRelease_;
    bool     lastPressed_;
    bool     holdHandled_;
    bool     skipTriggered_;
    uint32_t pressDownMs_;
    uint32_t lastReleaseMs_;
    uint8_t  tapCount_;

    void loadBotName(const char* name);
    bool readDoneFlag() const;
    void writeDoneFlag(bool done);
    void enterStage(Stage s, uint32_t nowMs);
    void celebrate(const char* msg, uint8_t style, Stage next, uint32_t durMs, uint32_t nowMs);
    void finish(bool celebrateDone, uint32_t nowMs);

    void drawCenteredStr(U8G2& display, int16_t y, const char* s) const;
    void drawHeart(U8G2& display, int16_t cx, int16_t cy, int16_t size) const;
    void drawSparkle(U8G2& display, int16_t cx, int16_t cy, int16_t r) const;
    void drawTopArrow(U8G2& display, uint32_t tMs, bool pulseHalo) const;
    void drawHappyArcs(U8G2& display, int16_t eyeY) const;
    void drawHeartEyes(U8G2& display, int16_t eyeY, int16_t size) const;
    void drawOpenEyes(U8G2& display,
                      int16_t eyeY,
                      int16_t eyeW,
                      int16_t eyeH,
                      int16_t lookX,
                      int16_t lookY) const;
    void drawBottomPill(U8G2& display, const char* text, const char* subText = nullptr) const;
};
