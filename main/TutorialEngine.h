#pragma once
#include <stdint.h>
#include <U8g2lib.h>
#include "Config.h"

/**
 * New User Experience: First-Boot Intro Sequence & Interactive Top-Touch Tutorial.
 *
 * Persists completion in isolated NVS namespace "mochitut" (key "done").
 *  - Act 1 (BOOT_SPARK -> BOOT_AWAKEN -> BOOT_GREET): automatic ~5.2s cinematic (Wi-Fi OFF)
 *  - Act 2 (STEP_TAP1 -> STEP_HOLD -> STEP_TAP2 -> STEP_TAP4): core top-pad gestures
 *  - Act 3 (STEP_MENU_OPEN -> STEP_MENU_TOUR): Tap+Hold to open, then tour 6 key menu areas
 *  - Act 4 (STEP_WIFI_ON -> STEP_SCAN_QR -> DONE_CELEB): 3x Tap turns Wi-Fi ON + Scan QR on box
 *  - Safety: dual-edge debounce (25ms rise / 45ms fall), 8s skip-hold, 60s inactivity timeout.
 */
class TutorialEngine {
public:
    TutorialEngine();

    void setWifiCallbacks(void (*enableWifiFn)(),
                          bool (*isWifiOnFn)(),
                          bool (*isApModeFn)(),
                          uint8_t (*apStationCountFn)() = nullptr);

    bool isFirstBootPending() const;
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
        STEP_MENU_OPEN,
        STEP_MENU_TOUR,
        STEP_GET_APP,
        STEP_WIFI_ON,
        STEP_WIFI_QR,
        STEP_OPEN_APP,
        CELEB,
        DONE_CELEB
    };

    static constexpr uint8_t TOUR_ITEM_COUNT = 6;

    bool     active_;
    bool     justFinished_;
    Stage    stage_;
    Stage    nextStage_;
    uint32_t stageStartMs_;
    uint32_t lastActivityMs_;
    uint32_t celebDurationMs_;
    char     celebTitle_[24];
    char     botName_[16];
    uint8_t  celebStyle_; // 0=happy, 1=hearts, 2=wink, 3=stars

    // Hint overlay for gentle wrong-gesture correction
    char     hintMsg_[24];
    uint32_t hintUntilMs_;

    // Dual-edge debounced touch detector state
    bool     rawCandState_;
    uint32_t rawCandSinceMs_;
    bool     stablePressed_;
    bool     waitRelease_;
    bool     holdHandled_;
    bool     skipTriggered_;
    uint32_t pressDownMs_;
    uint32_t lastReleaseMs_;
    uint8_t  tapCount_;

    // Menu tour state
    uint8_t  tourCursor_;
    uint8_t  tourVisitedMask_;
    char     tourPreviewMsg_[26];
    uint32_t tourPreviewUntilMs_;

    // Deferred Wi-Fi activation (rendered cleanly before blocking Wi-Fi init)
    bool     pendingWifiEnable_;
    void     (*enableWifiFn_)();
    bool     (*isWifiOnFn_)();
    bool     (*isApModeFn_)();
    uint8_t  (*apStationCountFn_)();

    void loadBotName(const char* name);
    bool readDoneFlag() const;
    void writeDoneFlag(bool done);
    void enterStage(Stage s, uint32_t nowMs);
    void showHint(const char* msg, uint32_t nowMs, uint32_t durMs = 1350UL);
    void celebrate(const char* msg, uint8_t style, Stage next, uint32_t durMs, uint32_t nowMs);
    void finish(bool celebrateDone, uint32_t nowMs);
    uint8_t countVisitedBits(uint8_t mask) const;

    void drawCenteredStr(U8G2& display, int16_t y, const char* s) const;
    void drawHeart(U8G2& display, int16_t cx, int16_t cy, int16_t size) const;
    void drawSparkle(U8G2& display, int16_t cx, int16_t cy, int16_t r) const;
    void drawTopArrow(U8G2& display, uint32_t tMs, bool pulseHalo) const;
    void drawWifiIcon(U8G2& display, int16_t cx, int16_t cy, bool lit, uint32_t tMs) const;
    void drawQrGraphic(U8G2& display, int16_t x, int16_t y) const;
    void drawRealWifiQr(U8G2& display) const;
    void drawHappyArcs(U8G2& display, int16_t eyeY) const;
    void drawHeartEyes(U8G2& display, int16_t eyeY, int16_t size) const;
    void drawOpenEyes(U8G2& display,
                      int16_t eyeY,
                      int16_t eyeW,
                      int16_t eyeH,
                      int16_t lookX,
                      int16_t lookY) const;
    void drawSkipOverlayBar(U8G2& display, uint32_t heldMs) const;
    void drawBottomPill(U8G2& display, const char* text, const char* subText = nullptr) const;
};
