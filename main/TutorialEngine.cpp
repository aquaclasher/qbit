#include "TutorialEngine.h"
#include "WifiQrBitmap.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef TARGET_ESP32_C3
#include <Preferences.h>
#endif

namespace {
constexpr const char* NVS_NS           = "mochitut";
constexpr const char* NVS_KEY_DONE     = "done";

constexpr uint32_t SPARK_MS            = 1200UL;
constexpr uint32_t AWAKEN_MS           = 2000UL;
constexpr uint32_t GREET_MS            = 2000UL;

constexpr uint32_t DEBOUNCE_RISE_MS    = 25UL;
constexpr uint32_t DEBOUNCE_FALL_MS    = 45UL;   // Tolerates capacitive rubbing/petting flicker
constexpr uint32_t SHORT_TAP_MAX_MS    = 420UL;
constexpr uint32_t HOLD_ACTION_MS      = 500UL;
constexpr uint32_t HOLD_SKIP_MS        = 8000UL; // Long 8s hold prevents accidental skip while petting
constexpr uint32_t SKIP_BAR_SHOW_MS    = 3500UL;
constexpr uint32_t TAP_WINDOW_MS       = 480UL;
constexpr uint32_t MENU_OPEN_WAIT_MS   = 1800UL; // Generous window after 1st tap to lift & hold
constexpr uint32_t TAP4_FALLBACK_MS    = 10000UL;
constexpr uint32_t INACTIVITY_TIMEOUT  = 60000UL;
constexpr uint32_t SETUP_WAIT_TIMEOUT  = 300000UL; // 5 min for APK download / Play Protect / QR scan
constexpr float    PI_F                = 3.1415926f;

int16_t clampI16(int16_t v, int16_t lo, int16_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

const char* tourTitle(uint8_t idx) {
    switch (idx) {
        case 0:  return "Mode: Living";
        case 1:  return "Feed QBit";
        case 2:  return "IMU & Calib";
        case 3:  return "Games & Clock";
        case 4:  return "Bright & Batt";
        default: return "> Next: Wi-Fi";
    }
}

const char* tourDesc(uint8_t idx) {
    switch (idx) {
        case 0:  return "Auto moods & idle life";
        case 1:  return "Snack & eating anims";
        case 2:  return "Tilt, desk & calibrate";
        case 3:  return "6 games + NTP weather";
        case 4:  return "OLED, flip & battery";
        default: return "Hold top to continue!";
    }
}

const char* tourPreview(uint8_t idx) {
    switch (idx) {
        case 0:  return "LIVING / DEMO / STILL";
        case 1:  return "NOM NOM! SNACK TIME";
        case 2:  return "AUTO / DESK / KEY";
        case 3:  return "4X GAMES, CLOCK IN MENU";
        case 4:  return "LOW/MED/HI + BATT INFO";
        default: return "LET'S TURN ON WI-FI!";
    }
}
} // namespace

TutorialEngine::TutorialEngine()
    : active_(false),
      justFinished_(false),
      stage_(Stage::IDLE),
      nextStage_(Stage::IDLE),
      stageStartMs_(0),
      lastActivityMs_(0),
      celebDurationMs_(1100UL),
      celebStyle_(0),
      hintUntilMs_(0),
      rawCandState_(false),
      rawCandSinceMs_(0),
      stablePressed_(false),
      waitRelease_(false),
      holdHandled_(false),
      skipTriggered_(false),
      pressDownMs_(0),
      lastReleaseMs_(0),
      tapCount_(0),
      tourCursor_(0),
      tourVisitedMask_(0),
      tourPreviewUntilMs_(0),
      pendingWifiEnable_(false),
      enableWifiFn_(nullptr),
      isWifiOnFn_(nullptr),
      isApModeFn_(nullptr),
      apStationCountFn_(nullptr) {
    celebTitle_[0]     = '\0';
    hintMsg_[0]        = '\0';
    tourPreviewMsg_[0] = '\0';
    strncpy(botName_, "QBIT", sizeof(botName_));
    botName_[sizeof(botName_) - 1] = '\0';
}

void TutorialEngine::setWifiCallbacks(void (*enableWifiFn)(),
                                      bool (*isWifiOnFn)(),
                                      bool (*isApModeFn)(),
                                      uint8_t (*apStationCountFn)()) {
    enableWifiFn_     = enableWifiFn;
    isWifiOnFn_       = isWifiOnFn;
    isApModeFn_       = isApModeFn;
    apStationCountFn_ = apStationCountFn;
}

void TutorialEngine::loadBotName(const char* name) {
    if (name == nullptr || name[0] == '\0') {
        strncpy(botName_, "QBIT", sizeof(botName_));
        botName_[sizeof(botName_) - 1] = '\0';
        return;
    }
    size_t j = 0;
    for (size_t i = 0; name[i] != '\0' && j + 1 < sizeof(botName_); ++i) {
        char c = name[i];
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - ('a' - 'A'));
        }
        if (c >= 32 && c <= 126) {
            botName_[j++] = c;
        }
    }
    if (j == 0) {
        strncpy(botName_, "QBIT", sizeof(botName_));
        botName_[sizeof(botName_) - 1] = '\0';
    } else {
        botName_[j] = '\0';
    }
}

bool TutorialEngine::readDoneFlag() const {
#ifdef TARGET_ESP32_C3
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return false;
    }
    bool done = prefs.getBool(NVS_KEY_DONE, false);
    prefs.end();
    return done;
#else
    return true;
#endif
}

void TutorialEngine::writeDoneFlag(bool done) {
#ifdef TARGET_ESP32_C3
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putBool(NVS_KEY_DONE, done);
    prefs.end();
#else
    (void)done;
#endif
}

bool TutorialEngine::isFirstBootPending() const {
    return !readDoneFlag();
}

void TutorialEngine::begin(uint32_t nowMs, const char* botName) {
    loadBotName(botName);
    if (!readDoneFlag()) {
        start(nowMs, botName);
    }
}

void TutorialEngine::start(uint32_t nowMs, const char* botName) {
    loadBotName(botName);
    active_             = true;
    justFinished_       = false;
    pendingWifiEnable_  = false;
    rawCandState_       = false;
    rawCandSinceMs_     = nowMs;
    stablePressed_      = false;
    waitRelease_        = false;
    holdHandled_        = false;
    skipTriggered_      = false;
    pressDownMs_        = nowMs;
    lastReleaseMs_      = nowMs;
    tapCount_           = 0;
    hintMsg_[0]         = '\0';
    hintUntilMs_        = 0;
    tourCursor_         = 0;
    tourVisitedMask_    = 0x01;
    tourPreviewMsg_[0]  = '\0';
    tourPreviewUntilMs_ = 0;
    lastActivityMs_     = nowMs;
    enterStage(Stage::BOOT_SPARK, nowMs);
}

void TutorialEngine::armFirstBoot() {
    writeDoneFlag(false);
}

bool TutorialEngine::consumeJustFinished() {
    if (!justFinished_) return false;
    justFinished_ = false;
    return true;
}

uint8_t TutorialEngine::countVisitedBits(uint8_t mask) const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < TOUR_ITEM_COUNT; ++i) {
        if ((mask >> i) & 1U) ++c;
    }
    return c;
}

void TutorialEngine::showHint(const char* msg, uint32_t nowMs, uint32_t durMs) {
    strncpy(hintMsg_, msg, sizeof(hintMsg_) - 1);
    hintMsg_[sizeof(hintMsg_) - 1] = '\0';
    hintUntilMs_ = nowMs + durMs;
}

void TutorialEngine::enterStage(Stage s, uint32_t nowMs) {
    stage_              = s;
    stageStartMs_       = nowMs;
    lastActivityMs_     = nowMs;
    tapCount_           = 0;
    holdHandled_        = false;
    skipTriggered_      = false;
    hintMsg_[0]         = '\0';
    hintUntilMs_        = 0;
    if (s == Stage::STEP_MENU_TOUR) {
        tourCursor_         = 0;
        tourVisitedMask_    = 0x01;
        tourPreviewMsg_[0]  = '\0';
        tourPreviewUntilMs_ = 0;
    }
    if (stablePressed_) {
        waitRelease_ = true;
    } else {
        waitRelease_ = false;
    }
}

void TutorialEngine::celebrate(const char* msg, uint8_t style, Stage next, uint32_t durMs, uint32_t nowMs) {
    strncpy(celebTitle_, msg, sizeof(celebTitle_) - 1);
    celebTitle_[sizeof(celebTitle_) - 1] = '\0';
    celebStyle_      = style;
    nextStage_       = next;
    celebDurationMs_ = durMs;
    enterStage(Stage::CELEB, nowMs);
}

void TutorialEngine::finish(bool celebrateDone, uint32_t nowMs) {
    writeDoneFlag(true);
    pendingWifiEnable_ = false;
    if (celebrateDone) {
        enterStage(Stage::DONE_CELEB, nowMs);
    } else {
        active_       = false;
        stage_        = Stage::IDLE;
        justFinished_ = true;
    }
}

void TutorialEngine::updateTouch(bool rawPressed, uint32_t nowMs) {
    if (!active_ || pendingWifiEnable_) return;

    // Dual-edge software debounce (25ms rise, 45ms fall so rubbing never drops a hold)
    if (rawPressed != rawCandState_) {
        rawCandState_   = rawPressed;
        rawCandSinceMs_ = nowMs;
    }
    bool rising  = false;
    bool falling = false;
    if (rawCandState_ != stablePressed_) {
        uint32_t reqMs = rawCandState_ ? DEBOUNCE_RISE_MS : DEBOUNCE_FALL_MS;
        if (static_cast<uint32_t>(nowMs - rawCandSinceMs_) >= reqMs) {
            stablePressed_ = rawCandState_;
            if (stablePressed_) rising = true;
            else falling = true;
        }
    }

    // Ignore touches during automatic cinematic boot / celebration playback
    if (stage_ == Stage::BOOT_SPARK || stage_ == Stage::BOOT_AWAKEN ||
        stage_ == Stage::BOOT_GREET || stage_ == Stage::CELEB ||
        stage_ == Stage::DONE_CELEB) {
        if (falling) {
            waitRelease_ = false;
        }
        return;
    }

    if (waitRelease_) {
        if (falling) {
            waitRelease_ = false;
            holdHandled_ = false;
            tapCount_    = 0;
        }
        return;
    }

    if (rising) {
        pressDownMs_    = nowMs;
        holdHandled_    = false;
        skipTriggered_  = false;
        lastActivityMs_ = nowMs;
    }

    uint32_t heldMs = stablePressed_ ? static_cast<uint32_t>(nowMs - pressDownMs_) : 0UL;

    // Long skip-hold (>= 8.0s) exits cleanly from any interactive step
    if (stablePressed_ && !skipTriggered_ && heldMs >= HOLD_SKIP_MS) {
        skipTriggered_ = true;
        holdHandled_   = true;
        finish(false, nowMs);
        return;
    }

    // Hold gesture handling (direct hold OR tap-release-hold depending on stage)
    if (stablePressed_ && !holdHandled_ && heldMs >= HOLD_ACTION_MS) {
        switch (stage_) {
            case Stage::STEP_HOLD:
                // Direct hold works immediately — zero prior tap needed!
                if (tapCount_ == 0) {
                    holdHandled_ = true;
                    tapCount_    = 0;
                    celebrate("PURR~ <3", 1, Stage::STEP_TAP2, 1250UL, nowMs);
                    return;
                }
                break;

            case Stage::STEP_MENU_OPEN:
                if (tapCount_ >= 1) {
                    // Authentic Tap -> Release -> Hold gesture!
                    holdHandled_ = true;
                    tapCount_    = 0;
                    celebrate("MENU OPENED!", 0, Stage::STEP_MENU_TOUR, 1100UL, nowMs);
                    return;
                } else {
                    // Gentle guidance if they held straight away
                    holdHandled_ = true;
                    showHint("TAP 1ST, THEN HOLD!", nowMs, 1500UL);
                    return;
                }

            case Stage::STEP_MENU_TOUR:
                holdHandled_ = true;
                tapCount_    = 0;
                if (tourCursor_ == TOUR_ITEM_COUNT - 1 || countVisitedBits(tourVisitedMask_) >= 4) {
                    celebrate("MENU MASTER!", 3, Stage::STEP_GET_APP, 1150UL, nowMs);
                } else {
                    strncpy(tourPreviewMsg_, tourPreview(tourCursor_), sizeof(tourPreviewMsg_) - 1);
                    tourPreviewMsg_[sizeof(tourPreviewMsg_) - 1] = '\0';
                    tourPreviewUntilMs_ = nowMs + 1400UL;
                    tourCursor_ = static_cast<uint8_t>((tourCursor_ + 1U) % TOUR_ITEM_COUNT);
                    tourVisitedMask_ |= static_cast<uint8_t>(1U << tourCursor_);
                }
                return;

            case Stage::STEP_GET_APP:
                holdHandled_ = true;
                tapCount_    = 0;
                enterStage(Stage::STEP_WIFI_ON, nowMs);
                return;

            case Stage::STEP_WIFI_QR:
            case Stage::STEP_OPEN_APP:
                holdHandled_ = true;
                tapCount_    = 0;
                finish(true, nowMs);
                return;

            case Stage::STEP_TAP1:
                holdHandled_ = true;
                tapCount_    = 0;
                showHint("QUICK TAP! NOT HOLD", nowMs);
                return;

            case Stage::STEP_TAP2:
            case Stage::STEP_TAP4:
            case Stage::STEP_WIFI_ON:
                holdHandled_ = true;
                tapCount_    = 0;
                showHint("QUICK TAPS!", nowMs);
                return;

            default:
                break;
        }
    }

    // Short tap release handling
    if (falling && !holdHandled_) {
        uint32_t pressDur = static_cast<uint32_t>(nowMs - pressDownMs_);
        if (pressDur <= SHORT_TAP_MAX_MS) {
            lastActivityMs_ = nowMs;
            ++tapCount_;
            lastReleaseMs_ = nowMs;

            if (stage_ == Stage::STEP_TAP1 && tapCount_ >= 1) {
                tapCount_ = 0;
                celebrate("NICE! 1X = ACT", 0, Stage::STEP_HOLD, 1100UL, nowMs);
                return;
            }
            if (stage_ == Stage::STEP_HOLD) {
                // Short tap while on Pet step -> nudge user to hold instead
                tapCount_ = 0;
                showHint("HOLD IT DOWN!", nowMs);
                return;
            }
            if (stage_ == Stage::STEP_TAP2 && tapCount_ >= 2) {
                tapCount_ = 0;
                celebrate("MOOD CHANGED!", 2, Stage::STEP_TAP4, 1100UL, nowMs);
                return;
            }
            if (stage_ == Stage::STEP_TAP4 && tapCount_ >= 4) {
                tapCount_ = 0;
                celebrate("6 MINI GAMES!", 3, Stage::STEP_MENU_OPEN, 1150UL, nowMs);
                return;
            }
            if (stage_ == Stage::STEP_MENU_OPEN) {
                // Keep tapCount_ == 1 armed for Tap -> Release -> Hold
                if (tapCount_ > 1) {
                    tapCount_ = 1;
                }
                showHint("NOW HOLD TOP!", nowMs, MENU_OPEN_WAIT_MS);
                return;
            }
            if (stage_ == Stage::STEP_MENU_TOUR && tapCount_ >= 2) {
                // 2x tap = UP (circular), matching real OLED menu!
                tapCount_ = 0;
                tourCursor_ = (tourCursor_ == 0)
                                  ? static_cast<uint8_t>(TOUR_ITEM_COUNT - 1)
                                  : static_cast<uint8_t>(tourCursor_ - 1U);
                tourVisitedMask_ |= static_cast<uint8_t>(1U << tourCursor_);
                return;
            }
            if (stage_ == Stage::STEP_GET_APP && tapCount_ >= 1) {
                tapCount_ = 0;
                enterStage(Stage::STEP_WIFI_ON, nowMs);
                return;
            }
            if (stage_ == Stage::STEP_WIFI_ON && tapCount_ >= 3) {
                tapCount_ = 0;
                pendingWifiEnable_ = true; // Rendered cleanly in updateAndRender()
                return;
            }
            if ((stage_ == Stage::STEP_WIFI_QR || stage_ == Stage::STEP_OPEN_APP) && tapCount_ >= 1) {
                tapCount_ = 0;
                finish(true, nowMs);
                return;
            }
        }
    }

    // Resolve pending multi-tap sequence once window expires
    if (!stablePressed_ && tapCount_ > 0) {
        uint32_t waitMs = (stage_ == Stage::STEP_MENU_OPEN) ? MENU_OPEN_WAIT_MS : TAP_WINDOW_MS;
        if (static_cast<uint32_t>(nowMs - lastReleaseMs_) >= waitMs) {
            if (stage_ == Stage::STEP_MENU_TOUR && tapCount_ == 1) {
                // 1x tap = DOWN (circular), matching real OLED menu!
                tourCursor_ = static_cast<uint8_t>((tourCursor_ + 1U) % TOUR_ITEM_COUNT);
                tourVisitedMask_ |= static_cast<uint8_t>(1U << tourCursor_);
            } else if (stage_ == Stage::STEP_TAP4 &&
                       static_cast<uint32_t>(nowMs - stageStartMs_) >= TAP4_FALLBACK_MS) {
                tapCount_ = 0;
                celebrate("6 MINI GAMES!", 3, Stage::STEP_MENU_OPEN, 1150UL, nowMs);
                return;
            }
            tapCount_ = 0;
        }
    }
}

void TutorialEngine::drawCenteredStr(U8G2& display, int16_t y, const char* s) const {
    int16_t w = static_cast<int16_t>(display.getStrWidth(s));
    int16_t x = static_cast<int16_t>((SCREEN_WIDTH - w) / 2);
    if (x < 0) x = 0;
    display.drawStr(x, y, s);
}

void TutorialEngine::drawHeart(U8G2& display, int16_t cx, int16_t cy, int16_t size) const {
    int16_t r = clampI16(static_cast<int16_t>(size / 3), 2, 10);
    display.drawDisc(cx - r, cy - r / 2, r);
    display.drawDisc(cx + r, cy - r / 2, r);
    display.drawTriangle(cx - r * 2, cy - r / 4, cx + r * 2, cy - r / 4, cx, cy + r * 2 + 1);
}

void TutorialEngine::drawSparkle(U8G2& display, int16_t cx, int16_t cy, int16_t r) const {
    if (r <= 0) return;
    display.drawVLine(cx, cy - r, r * 2 + 1);
    display.drawHLine(cx - r, cy, r * 2 + 1);
    if (r >= 3) {
        display.drawPixel(cx - 1, cy - 1);
        display.drawPixel(cx + 1, cy - 1);
        display.drawPixel(cx - 1, cy + 1);
        display.drawPixel(cx + 1, cy + 1);
    }
}

void TutorialEngine::drawTopArrow(U8G2& display, uint32_t tMs, bool pulseHalo) const {
    float   wave = sinf(static_cast<float>(tMs) * 0.0085f);
    int16_t bob  = static_cast<int16_t>(wave * 2.5f);
    int16_t tipY = static_cast<int16_t>(3 + bob);
    if (tipY < 1) tipY = 1;

    uint8_t phase = static_cast<uint8_t>((tMs / 35UL) % 18UL);
    int16_t rx1   = static_cast<int16_t>(10 + phase * 2);
    if (rx1 <= 46) {
        display.drawHLine(64 - rx1, 0, rx1 * 2);
    }
    if (pulseHalo) {
        int16_t hr = static_cast<int16_t>(14 + static_cast<int16_t>((sinf(static_cast<float>(tMs) * 0.007f) + 1.0f) * 6.0f));
        display.drawHLine(64 - hr, 1, hr * 2);
    }

    display.drawTriangle(64, tipY, 56, tipY + 7, 72, tipY + 7);
    display.drawBox(62, tipY + 7, 5, 6);

    if (phase < 9) {
        display.drawDisc(44, 5, 1);
        display.drawDisc(84, 5, 1);
    }
}

void TutorialEngine::drawWifiIcon(U8G2& display, int16_t cx, int16_t cy, bool lit, uint32_t tMs) const {
    uint8_t wave = static_cast<uint8_t>((tMs / 320UL) % 4UL);
    display.drawDisc(cx, cy + 7, 2);
    if (lit || wave >= 1) display.drawCircle(cx, cy + 7, 6, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    if (lit || wave >= 2) display.drawCircle(cx, cy + 7, 11, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    if (lit || wave >= 3) display.drawCircle(cx, cy + 7, 16, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
}

void TutorialEngine::drawQrGraphic(U8G2& display, int16_t x, int16_t y) const {
    // Crisp 34x34 stylized QR icon with white quiet frame
    display.drawRBox(x - 2, y - 2, 34, 34, 2);
    display.setDrawColor(0);
    display.drawBox(x, y, 30, 30);
    display.setDrawColor(1);

    // Three finder squares
    display.drawFrame(x + 2, y + 2, 9, 9);
    display.drawBox(x + 4, y + 4, 5, 5);
    display.drawFrame(x + 19, y + 2, 9, 9);
    display.drawBox(x + 21, y + 4, 5, 5);
    display.drawFrame(x + 2, y + 19, 9, 9);
    display.drawBox(x + 4, y + 21, 5, 5);

    // Timing & data dots
    display.drawBox(x + 13, y + 4, 3, 2);
    display.drawBox(x + 14, y + 8, 2, 3);
    display.drawBox(x + 4, y + 13, 3, 3);
    display.drawBox(x + 9, y + 14, 4, 2);
    display.drawBox(x + 15, y + 13, 4, 4);
    display.drawBox(x + 22, y + 13, 2, 3);
    display.drawBox(x + 26, y + 14, 2, 4);
    display.drawBox(x + 13, y + 20, 3, 3);
    display.drawBox(x + 18, y + 19, 3, 2);
    display.drawBox(x + 23, y + 19, 4, 3);
    display.drawBox(x + 14, y + 25, 4, 3);
    display.drawBox(x + 20, y + 24, 3, 4);
    display.drawBox(x + 25, y + 25, 3, 3);
}

void TutorialEngine::drawRealWifiQr(U8G2& display) const {
    // Solid white 64x64 background on left half (3px quiet zone around 29x29 @ 2x2px)
    display.setDrawColor(1);
    display.drawBox(0, 0, 64, 64);
    display.setDrawColor(0);
    for (uint8_t y = 0; y < WIFI_QR_SIZE; ++y) {
        for (uint8_t x = 0; x < WIFI_QR_SIZE; ++x) {
            if (wifiQrModule(x, y)) {
                display.drawBox(static_cast<int16_t>(3 + x * 2),
                                static_cast<int16_t>(3 + y * 2),
                                2, 2);
            }
        }
    }
    display.setDrawColor(1);
}

void TutorialEngine::drawHappyArcs(U8G2& display, int16_t eyeY) const {
    const int16_t centers[2] = {40, 88};
    for (int i = 0; i < 2; ++i) {
        int16_t cx = centers[i];
        display.drawFilledEllipse(cx, eyeY + 2, 13, 10);
        display.setDrawColor(0);
        display.drawFilledEllipse(cx, eyeY + 7, 13, 10);
        display.setDrawColor(1);
    }
}

void TutorialEngine::drawHeartEyes(U8G2& display, int16_t eyeY, int16_t size) const {
    drawHeart(display, 40, eyeY, size);
    drawHeart(display, 88, eyeY, size);
}

void TutorialEngine::drawOpenEyes(U8G2& display,
                                  int16_t eyeY,
                                  int16_t eyeW,
                                  int16_t eyeH,
                                  int16_t lookX,
                                  int16_t lookY) const {
    if (eyeW < 4) eyeW = 4;
    if (eyeH < 2) eyeH = 2;
    int16_t rad = clampI16(static_cast<int16_t>((eyeH < eyeW ? eyeH : eyeW) / 3), 1, 8);
    const int16_t baseXs[2] = {40, 88};
    for (int i = 0; i < 2; ++i) {
        int16_t ex = static_cast<int16_t>(baseXs[i] + lookX - eyeW / 2);
        int16_t ey = static_cast<int16_t>(eyeY + lookY - eyeH / 2);
        display.drawRBox(ex, ey, eyeW, eyeH, rad);
        if (eyeH >= 12) {
            display.setDrawColor(0);
            display.drawDisc(static_cast<int16_t>(ex + eyeW / 4 + 1),
                             static_cast<int16_t>(ey + eyeH / 4 + 1),
                             2);
            display.setDrawColor(1);
        }
    }
}

void TutorialEngine::drawSkipOverlayBar(U8G2& display, uint32_t heldMs) const {
    if (heldMs < SKIP_BAR_SHOW_MS) return;
    int16_t pct = clampI16(
        static_cast<int16_t>(((heldMs - SKIP_BAR_SHOW_MS) * 100UL) / (HOLD_SKIP_MS - SKIP_BAR_SHOW_MS)),
        0, 100);
    display.drawRBox(14, 18, 100, 16, 3);
    display.setDrawColor(0);
    display.setFont(u8g2_font_4x6_tf);
    drawCenteredStr(display, 25, "KEEP HOLDING TO SKIP");
    display.drawFrame(20, 27, 88, 4);
    display.drawBox(21, 28, static_cast<int16_t>((86 * pct) / 100), 2);
    display.setDrawColor(1);
}

void TutorialEngine::drawBottomPill(U8G2& display, const char* text, const char* subText) const {
    if (subText != nullptr && subText[0] != '\0') {
        display.drawRBox(4, 46, SCREEN_WIDTH - 8, 17, 4);
        display.setDrawColor(0);
        display.setFont(u8g2_font_5x7_tf);
        drawCenteredStr(display, 54, text);
        display.setFont(u8g2_font_4x6_tf);
        drawCenteredStr(display, 61, subText);
        display.setDrawColor(1);
    } else {
        display.drawRBox(6, 50, SCREEN_WIDTH - 12, 13, 4);
        display.setDrawColor(0);
        display.setFont(u8g2_font_5x7_tf);
        drawCenteredStr(display, 59, text);
        display.setDrawColor(1);
    }
}

void TutorialEngine::updateAndRender(U8G2& display, uint32_t nowMs) {
    if (!active_) return;

    // Deferred Wi-Fi startup: show a clean status frame BEFORE blocking Wi-Fi init
    if (pendingWifiEnable_) {
        display.clearBuffer();
        display.setDrawColor(1);
        drawWifiIcon(display, 64, 20, true, nowMs);
        drawBottomPill(display, "TURNING WI-FI ON", "PLEASE WAIT...");
        display.sendBuffer();
        yield();

        if (enableWifiFn_ != nullptr) {
            enableWifiFn_();
        }
        yield();
        pendingWifiEnable_ = false;
        enterStage(Stage::STEP_WIFI_QR, millis());
        return;
    }

    uint32_t t = static_cast<uint32_t>(nowMs - stageStartMs_);
    bool hintActive = (hintMsg_[0] != '\0' && static_cast<int32_t>(hintUntilMs_ - nowMs) > 0);
    uint32_t heldMs = (stablePressed_ && !waitRelease_ && !holdHandled_)
                          ? static_cast<uint32_t>(nowMs - pressDownMs_)
                          : 0UL;

    // Inactivity auto-exit safety on interactive steps (5 min on download/QR screens)
    if (stage_ != Stage::BOOT_SPARK && stage_ != Stage::BOOT_AWAKEN &&
        stage_ != Stage::BOOT_GREET && stage_ != Stage::CELEB &&
        stage_ != Stage::DONE_CELEB && stage_ != Stage::IDLE) {
        uint32_t maxIdle = (stage_ == Stage::STEP_GET_APP ||
                            stage_ == Stage::STEP_WIFI_QR ||
                            stage_ == Stage::STEP_OPEN_APP)
                               ? SETUP_WAIT_TIMEOUT
                               : INACTIVITY_TIMEOUT;
        if (static_cast<uint32_t>(nowMs - lastActivityMs_) >= maxIdle) {
            finish(false, nowMs);
            return;
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    switch (stage_) {
        case Stage::BOOT_SPARK: {
            float p = static_cast<float>(t) / static_cast<float>(SPARK_MS);
            if (p > 1.0f) p = 1.0f;
            float ease = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);

            if (p < 0.35f) {
                float lp = p / 0.35f;
                int16_t hw = static_cast<int16_t>(lp * 60.0f);
                display.drawHLine(64 - hw, 32, hw * 2);
                display.drawDisc(64, 32, 2);
            } else {
                float bp = (p - 0.35f) / 0.65f;
                int16_t bh = static_cast<int16_t>(2.0f + bp * 54.0f);
                if (bh > 56) bh = 56;
                int16_t top = static_cast<int16_t>(32 - bh / 2);
                display.drawRFrame(6, top, 116, bh, 8);
                if (bh >= 28) {
                    display.setFont(u8g2_font_6x10_tf);
                    drawCenteredStr(display, 32, "QBIT");
                    display.setFont(u8g2_font_4x6_tf);
                    drawCenteredStr(display, 43, "WAKING UP...");
                }
                int16_t sr = static_cast<int16_t>(1.0f + ease * 3.0f);
                drawSparkle(display, 18, 14, sr);
                drawSparkle(display, 110, 16, static_cast<int16_t>(sr - 1));
                drawSparkle(display, 106, 49, static_cast<int16_t>(sr - 1));
            }
            if (t >= SPARK_MS) enterStage(Stage::BOOT_AWAKEN, nowMs);
            break;
        }

        case Stage::BOOT_AWAKEN: {
            int16_t eyeH = 26;
            int16_t lookX = 0;
            if (t < 380UL) {
                eyeH = static_cast<int16_t>(2.0f + (static_cast<float>(t) / 380.0f) * 24.0f);
            } else if (t < 820UL) {
                lookX = static_cast<int16_t>(-sinf((static_cast<float>(t - 380UL) / 440.0f) * PI_F * 0.5f) * 8.0f);
            } else if (t < 1320UL) {
                lookX = static_cast<int16_t>(-8.0f + sinf((static_cast<float>(t - 820UL) / 500.0f) * PI_F * 0.5f) * 16.0f);
            } else if (t < 1620UL) {
                lookX = static_cast<int16_t>(8.0f * (1.0f - static_cast<float>(t - 1320UL) / 300.0f));
            } else if ((t >= 1660UL && t < 1770UL) || (t >= 1830UL && t < 1930UL)) {
                eyeH = 3;
            }
            drawOpenEyes(display, 27, 25, eyeH, lookX, 0);
            display.drawRBox(58 + lookX / 3, 47, 12, 3, 1);
            if (t >= AWAKEN_MS) enterStage(Stage::BOOT_GREET, nowMs);
            break;
        }

        case Stage::BOOT_GREET: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.008f) * 2.0f);
            drawHappyArcs(display, static_cast<int16_t>(24 + bob));
            display.drawCircle(64, 34 + bob, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            int16_t hy = static_cast<int16_t>(14 - ((t / 90UL) % 6UL));
            drawHeart(display, 14, hy, 7);
            drawHeart(display, 114, static_cast<int16_t>(hy + 2), 7);
            char greet[28];
            if (t < 1050UL) snprintf(greet, sizeof(greet), "HI! I'M %s", botName_);
            else            snprintf(greet, sizeof(greet), "LET'S MEET!");
            drawBottomPill(display, greet);
            if (t >= GREET_MS) enterStage(Stage::STEP_TAP1, nowMs);
            break;
        }

        case Stage::STEP_TAP1: {
            drawTopArrow(display, nowMs, false);
            int16_t eyeH = (t % 2900UL > 2760UL) ? 3 : 20;
            drawOpenEyes(display, 35, 22, eyeH, 0, -5);
            display.drawHLine(59, 46, 10);
            drawBottomPill(display, hintActive ? hintMsg_ : "TOUCH TOP! (1X)");
            drawSkipOverlayBar(display, heldMs);
            break;
        }

        case Stage::STEP_HOLD: {
            drawTopArrow(display, nowMs, true);
            if (stablePressed_ && !waitRelease_ && !holdHandled_ && tapCount_ == 0) {
                int16_t pct = clampI16(static_cast<int16_t>((heldMs * 100UL) / HOLD_ACTION_MS), 0, 100);
                drawHappyArcs(display, 33);
                display.drawFrame(24, 17, 80, 5);
                display.drawBox(25, 18, static_cast<int16_t>((78 * pct) / 100), 3);
                drawBottomPill(display, "KEEP HOLDING...");
            } else {
                int16_t eyeH = (t % 2700UL > 2560UL) ? 3 : 19;
                drawOpenEyes(display, 35, 22, eyeH, 0, -4);
                drawHeart(display, 109, static_cast<int16_t>(26 + static_cast<int16_t>(sinf(static_cast<float>(t) * 0.009f) * 2.0f)), 6);
                drawBottomPill(display, hintActive ? hintMsg_ : "HOLD TOP TO PET");
            }
            break;
        }

        case Stage::STEP_TAP2: {
            drawTopArrow(display, nowMs, false);
            int16_t lookX = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.0045f) * 5.0f);
            int16_t eyeH  = (t % 2600UL > 2460UL) ? 3 : 19;
            drawOpenEyes(display, 34, 22, eyeH, lookX, -2);
            if (hintActive) {
                drawBottomPill(display, hintMsg_);
            } else if (tapCount_ == 1) {
                drawBottomPill(display, "TAP AGAIN! (1/2)");
            } else {
                drawBottomPill(display, "TAP 2X: MOODS");
            }
            drawSkipOverlayBar(display, heldMs);
            break;
        }

        case Stage::STEP_TAP4: {
            drawTopArrow(display, nowMs, false);
            int16_t bounce = static_cast<int16_t>(fabsf(sinf(static_cast<float>(t) * 0.009f)) * 2.0f);
            drawOpenEyes(display, static_cast<int16_t>(33 - bounce), 23, 21, 0, -3);
            if (hintActive) {
                drawBottomPill(display, hintMsg_);
            } else if (tapCount_ > 0) {
                char prog[24];
                snprintf(prog, sizeof(prog), "KEEP TAPPING! %u/4", static_cast<unsigned>(tapCount_));
                drawBottomPill(display, prog);
            } else if (t >= TAP4_FALLBACK_MS) {
                drawBottomPill(display, "TAP 4X: GAMES", "OR TAP 1X NEXT");
            } else {
                drawBottomPill(display, "TAP 4X: GAMES");
            }
            drawSkipOverlayBar(display, heldMs);
            break;
        }

        case Stage::STEP_MENU_OPEN: {
            drawTopArrow(display, nowMs, tapCount_ >= 1);
            if (tapCount_ >= 1 && stablePressed_ && !waitRelease_ && !holdHandled_) {
                int16_t pct = clampI16(static_cast<int16_t>((heldMs * 100UL) / HOLD_ACTION_MS), 0, 100);
                drawHappyArcs(display, 33);
                display.drawFrame(24, 17, 80, 5);
                display.drawBox(25, 18, static_cast<int16_t>((78 * pct) / 100), 3);
                drawBottomPill(display, "HOLDING FOR MENU...");
            } else {
                int16_t eyeH = (t % 2800UL > 2660UL) ? 3 : 19;
                drawOpenEyes(display, 33, 21, eyeH, 0, -4);
                if (tapCount_ >= 1) {
                    drawBottomPill(display, "NOW HOLD TOP!", "STEP 2 OF 2");
                } else if (hintActive) {
                    drawBottomPill(display, hintMsg_, "1X TAP -> LIFT -> HOLD");
                } else {
                    drawBottomPill(display, "OPEN OLED MENU", "TAP ONCE, THEN HOLD");
                }
            }
            break;
        }

        case Stage::STEP_MENU_TOUR: {
            // Header mimicking real OLED Menu
            display.drawRBox(2, 1, SCREEN_WIDTH - 4, 12, 3);
            display.setDrawColor(0);
            display.setFont(u8g2_font_5x7_tf);
            display.drawStr(6, 10, "MENU TOUR");
            char cnt[10];
            snprintf(cnt, sizeof(cnt), "%u/%u", static_cast<unsigned>(tourCursor_ + 1U), static_cast<unsigned>(TOUR_ITEM_COUNT));
            display.drawStr(106, 10, cnt);
            display.setDrawColor(1);

            // Highlighted row + adjacent preview row
            display.drawRBox(3, 16, SCREEN_WIDTH - 6, 13, 3);
            display.setDrawColor(0);
            display.setFont(u8g2_font_6x10_tf);
            display.drawStr(8, 26, tourTitle(tourCursor_));
            display.setDrawColor(1);

            bool showPreview = (tourPreviewMsg_[0] != '\0' &&
                                static_cast<int32_t>(tourPreviewUntilMs_ - nowMs) > 0);
            display.setFont(u8g2_font_5x7_tf);
            drawCenteredStr(display, 40, showPreview ? tourPreviewMsg_ : tourDesc(tourCursor_));

            // Mini circular dots showing visited menu sections
            int16_t dx0 = 40;
            for (uint8_t i = 0; i < TOUR_ITEM_COUNT; ++i) {
                int16_t dx = static_cast<int16_t>(dx0 + i * 9);
                if (i == tourCursor_) display.drawDisc(dx, 47, 2);
                else if ((tourVisitedMask_ >> i) & 1U) display.drawCircle(dx, 47, 1);
                else display.drawPixel(dx, 47);
            }

            display.drawHLine(4, 52, SCREEN_WIDTH - 8);
            display.setFont(u8g2_font_4x6_tf);
            if (tourCursor_ == TOUR_ITEM_COUNT - 1) {
                drawCenteredStr(display, 61, "HOLD TOP -> WI-FI SETUP");
            } else {
                drawCenteredStr(display, 61, "1X:DOWN  2X:UP  HOLD:TRY");
            }
            break;
        }

        case Stage::STEP_GET_APP: {
            drawQrGraphic(display, 8, 9);
            display.setFont(u8g2_font_5x7_tf);
            display.drawStr(48, 17, "GET THE APP!");
            display.setFont(u8g2_font_4x6_tf);
            display.drawStr(48, 27, "SCAN QR ON BOX");
            display.drawStr(48, 37, "USE HOME WI-FI");
            if ((t / 500UL) % 2UL == 0UL) {
                drawBottomPill(display, "TAP TOP WHEN DONE");
            } else {
                display.drawRFrame(6, 50, SCREEN_WIDTH - 12, 13, 4);
                display.setFont(u8g2_font_5x7_tf);
                drawCenteredStr(display, 59, "TAP TOP WHEN DONE");
            }
            break;
        }

        case Stage::STEP_WIFI_ON: {
            bool alreadyOn = (isWifiOnFn_ != nullptr && isWifiOnFn_());
            drawTopArrow(display, nowMs, false);
            drawWifiIcon(display, 64, 29, alreadyOn, nowMs);
            if (hintActive) {
                drawBottomPill(display, hintMsg_);
            } else if (tapCount_ > 0) {
                char prog[24];
                snprintf(prog, sizeof(prog), "KEEP TAPPING! %u/3", static_cast<unsigned>(tapCount_));
                drawBottomPill(display, prog);
            } else if (alreadyOn) {
                drawBottomPill(display, "WI-FI IS ON!", "TAP 3X TO CONTINUE");
            } else {
                drawBottomPill(display, "TAP 3X: WI-FI ON", "WI-FI IS OFF NOW");
            }
            drawSkipOverlayBar(display, heldMs);
            break;
        }

        case Stage::STEP_WIFI_QR: {
            bool ap = (isApModeFn_ != nullptr && isApModeFn_());
            if (ap) {
                uint8_t staCount = (apStationCountFn_ != nullptr) ? apStationCountFn_() : 0U;
                if (staCount > 0U && t >= 400UL) {
                    writeDoneFlag(true); // Mark intro complete so Wi-Fi reboot boots straight to STA
                    celebrate("PHONE LINKED!", 1, Stage::STEP_OPEN_APP, 1200UL, nowMs);
                    break;
                }
                drawRealWifiQr(display);
                display.setFont(u8g2_font_5x7_tf);
                display.drawStr(69, 14, "SCAN TO");
                display.drawStr(69, 25, "JOIN WIFI");
                display.setFont(u8g2_font_4x6_tf);
                display.drawStr(69, 37, "MochiBot");
                display.drawStr(69, 45, "-Setup");
                display.drawStr(69, 57, "TAP = SKIP");
            } else {
                drawWifiIcon(display, 64, 21, true, nowMs);
                display.setFont(u8g2_font_5x7_tf);
                drawCenteredStr(display, 37, "WI-FI READY!");
                display.setFont(u8g2_font_4x6_tf);
                drawCenteredStr(display, 46, "OPEN APP -> mochi.local");
                drawBottomPill(display, "TAP TOP TO FINISH!");
            }
            break;
        }

        case Stage::STEP_OPEN_APP: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.01f) * 2.0f);
            drawHappyArcs(display, static_cast<int16_t>(22 + bob));
            drawSparkle(display, 14, 14, 3);
            drawSparkle(display, 114, 16, 3);
            drawBottomPill(display, "OPEN QBIT APP!", "FINISH SETUP THERE");
            break;
        }

        case Stage::CELEB: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.015f) * 2.0f);
            if (celebStyle_ == 1) {
                drawHeartEyes(display, static_cast<int16_t>(26 + bob), 12);
            } else if (celebStyle_ == 2) {
                display.drawRBox(28, 16 + bob, 24, 21, 7);
                display.setDrawColor(0);
                display.drawDisc(36, 22 + bob, 2);
                display.setDrawColor(1);
                display.drawFilledEllipse(88, 27 + bob, 13, 9);
                display.setDrawColor(0);
                display.drawFilledEllipse(88, 32 + bob, 13, 9);
                display.setDrawColor(1);
            } else if (celebStyle_ == 3) {
                drawOpenEyes(display, static_cast<int16_t>(25 + bob), 24, 23, 0, 0);
                drawSparkle(display, 14, 14, 4);
                drawSparkle(display, 114, 16, 4);
            } else {
                drawHappyArcs(display, static_cast<int16_t>(25 + bob));
            }
            drawSparkle(display, 18, 34, static_cast<int16_t>((t / 120UL) % 4UL + 1UL));
            drawSparkle(display, 110, 32, static_cast<int16_t>(((t + 180UL) / 120UL) % 4UL + 1UL));
            drawBottomPill(display, celebTitle_);
            if (t >= celebDurationMs_) enterStage(nextStage_, nowMs);
            break;
        }

        case Stage::DONE_CELEB: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.016f) * 2.5f);
            drawHappyArcs(display, static_cast<int16_t>(25 + bob));
            display.drawCircle(64, 34 + bob, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            drawSparkle(display, 16, 14, static_cast<int16_t>(2 + (t / 120UL) % 3UL));
            drawSparkle(display, 112, 16, static_cast<int16_t>(2 + ((t + 150UL) / 120UL) % 3UL));
            drawHeart(display, 18, 37, 6);
            drawHeart(display, 110, 37, 6);
            drawBottomPill(display, "ALL SET! <3");
            if (t >= 1300UL) {
                active_       = false;
                stage_        = Stage::IDLE;
                justFinished_ = true;
            }
            break;
        }

        case Stage::IDLE:
        default:
            active_ = false;
            break;
    }

    display.sendBuffer();
}
