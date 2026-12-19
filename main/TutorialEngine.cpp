#include "TutorialEngine.h"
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
constexpr uint32_t AWAKEN_MS           = 2200UL;
constexpr uint32_t GREET_MS            = 2200UL;

constexpr uint32_t HOLD_PET_MS         = 450UL;
constexpr uint32_t HOLD_SKIP_MS        = 8000UL;
constexpr uint32_t DEBOUNCE_MIN_MS     = 35UL;
constexpr uint32_t TAP_WINDOW_MS       = 360UL;
constexpr uint32_t TAP4_FALLBACK_MS    = 7000UL;
constexpr uint32_t INACTIVITY_TIMEOUT  = 45000UL;
constexpr float    PI_F                = 3.1415926f;

int16_t clampI16(int16_t v, int16_t lo, int16_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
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
      waitRelease_(false),
      lastPressed_(false),
      holdHandled_(false),
      skipTriggered_(false),
      pressDownMs_(0),
      lastReleaseMs_(0),
      tapCount_(0) {
    celebTitle_[0] = '\0';
    strncpy(botName_, "QBIT", sizeof(botName_));
    botName_[sizeof(botName_) - 1] = '\0';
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

void TutorialEngine::begin(uint32_t nowMs, const char* botName) {
    loadBotName(botName);
    if (!readDoneFlag()) {
        start(nowMs, botName);
    }
}

void TutorialEngine::start(uint32_t nowMs, const char* botName) {
    loadBotName(botName);
    active_         = true;
    justFinished_   = false;
    waitRelease_    = false;
    lastPressed_    = false;
    holdHandled_    = false;
    skipTriggered_  = false;
    pressDownMs_    = nowMs;
    lastReleaseMs_  = nowMs;
    tapCount_       = 0;
    lastActivityMs_ = nowMs;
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

void TutorialEngine::enterStage(Stage s, uint32_t nowMs) {
    stage_          = s;
    stageStartMs_   = nowMs;
    lastActivityMs_ = nowMs;
    tapCount_       = 0;
    holdHandled_    = false;
    if (lastPressed_) {
        waitRelease_ = true;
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
    if (celebrateDone) {
        enterStage(Stage::DONE_CELEB, nowMs);
    } else {
        active_       = false;
        stage_        = Stage::IDLE;
        justFinished_ = true;
    }
}

void TutorialEngine::updateTouch(bool rawPressed, uint32_t nowMs) {
    if (!active_) return;

    // Track press edges cleanly
    bool rising  = (!lastPressed_ && rawPressed);
    bool falling = (lastPressed_ && !rawPressed);

    // Ignore touches during automatic cinematic boot / celebration playback
    if (stage_ == Stage::BOOT_SPARK || stage_ == Stage::BOOT_AWAKEN ||
        stage_ == Stage::BOOT_GREET || stage_ == Stage::CELEB ||
        stage_ == Stage::DONE_CELEB) {
        lastPressed_ = rawPressed;
        if (falling) {
            waitRelease_ = false;
        }
        return;
    }

    if (waitRelease_) {
        lastPressed_ = rawPressed;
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

    // Long skip-hold (>= 8.0s) exits tutorial cleanly from any interactive step
    if (rawPressed && !skipTriggered_ && (nowMs - pressDownMs_ >= HOLD_SKIP_MS)) {
        skipTriggered_ = true;
        holdHandled_   = true;
        lastPressed_   = rawPressed;
        finish(false, nowMs);
        return;
    }

    // Hold-to-pet detection
    if (rawPressed && !holdHandled_ && (nowMs - pressDownMs_ >= HOLD_PET_MS)) {
        if (stage_ == Stage::STEP_HOLD) {
            holdHandled_ = true;
            tapCount_    = 0;
            celebrate("PURR~ <3", 1, Stage::STEP_TAP2, 1250UL, nowMs);
            lastPressed_ = rawPressed;
            return;
        }
        if (stage_ == Stage::STEP_MENU_TIP) {
            holdHandled_ = true;
            tapCount_    = 0;
            finish(true, nowMs);
            lastPressed_ = rawPressed;
            return;
        }
    }

    if (falling && !holdHandled_) {
        uint32_t heldMs = nowMs - pressDownMs_;
        if (heldMs >= DEBOUNCE_MIN_MS) {
            lastActivityMs_ = nowMs;
            ++tapCount_;
            lastReleaseMs_ = nowMs;

            // Fast immediate triggers for clear feedback
            if (stage_ == Stage::STEP_TAP1 && tapCount_ >= 1) {
                tapCount_ = 0;
                celebrate("NICE! 1X = ACT", 0, Stage::STEP_HOLD, 1100UL, nowMs);
            } else if (stage_ == Stage::STEP_TAP2 && tapCount_ >= 2) {
                tapCount_ = 0;
                celebrate("AWESOME!", 2, Stage::STEP_TAP4, 1100UL, nowMs);
            } else if (stage_ == Stage::STEP_TAP4 && tapCount_ >= 4) {
                tapCount_ = 0;
                celebrate("PLAY TIME!", 3, Stage::STEP_MENU_TIP, 1150UL, nowMs);
            } else if (stage_ == Stage::STEP_MENU_TIP && tapCount_ >= 1) {
                tapCount_ = 0;
                finish(true, nowMs);
            }
        }
    }

    // Fallback tap resolution after TAP_WINDOW_MS (lets user advance STEP_TAP4 after 7s)
    if (!rawPressed && tapCount_ > 0 && (nowMs - lastReleaseMs_ >= TAP_WINDOW_MS)) {
        if (stage_ == Stage::STEP_TAP4 && (nowMs - stageStartMs_ >= TAP4_FALLBACK_MS)) {
            tapCount_ = 0;
            celebrate("PLAY TIME!", 3, Stage::STEP_MENU_TIP, 1150UL, nowMs);
        } else {
            tapCount_ = 0;
        }
    }

    lastPressed_ = rawPressed;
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
    // Bouncing upward arrow pointing directly to the physical TTP223 pad on top
    float wave = sinf(static_cast<float>(tMs) * 0.0085f);
    int16_t bob = static_cast<int16_t>(wave * 2.5f);
    int16_t tipY = static_cast<int16_t>(3 + bob);
    if (tipY < 1) tipY = 1;

    // Concentric expanding ripple rings near top edge
    uint8_t phase = static_cast<uint8_t>((tMs / 35UL) % 18UL);
    int16_t rx1 = static_cast<int16_t>(10 + phase * 2);
    if (rx1 <= 46) {
        display.drawHLine(64 - rx1, 0, rx1 * 2);
    }
    if (pulseHalo) {
        int16_t hr = static_cast<int16_t>(14 + static_cast<int16_t>((sinf(static_cast<float>(tMs) * 0.007f) + 1.0f) * 6.0f));
        display.drawHLine(64 - hr, 1, hr * 2);
    }

    // Crisp filled upward arrow + stem
    display.drawTriangle(64, tipY, 56, tipY + 7, 72, tipY + 7);
    display.drawBox(62, tipY + 7, 5, 6);

    // Subtle flanking dots suggesting touch pad position
    int16_t dotAlpha = (phase < 9) ? 1 : 0;
    if (dotAlpha) {
        display.drawDisc(44, 5, 1);
        display.drawDisc(84, 5, 1);
    }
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
            int16_t shineX = static_cast<int16_t>(ex + eyeW / 4 + 1);
            int16_t shineY = static_cast<int16_t>(ey + eyeH / 4 + 1);
            display.drawDisc(shineX, shineY, 2);
            display.setDrawColor(1);
        }
    }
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

    uint32_t t = nowMs - stageStartMs_;

    // Inactivity auto-exit safety on interactive steps
    if (stage_ == Stage::STEP_TAP1 || stage_ == Stage::STEP_HOLD ||
        stage_ == Stage::STEP_TAP2 || stage_ == Stage::STEP_TAP4 ||
        stage_ == Stage::STEP_MENU_TIP) {
        if (nowMs - lastActivityMs_ >= INACTIVITY_TIMEOUT) {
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

            if (t >= SPARK_MS) {
                enterStage(Stage::BOOT_AWAKEN, nowMs);
            }
            break;
        }

        case Stage::BOOT_AWAKEN: {
            int16_t eyeH = 26;
            int16_t lookX = 0;
            int16_t lookY = 0;

            if (t < 420UL) {
                float lp = static_cast<float>(t) / 420.0f;
                eyeH = static_cast<int16_t>(2.0f + lp * 24.0f);
            } else if (t < 900UL) {
                float lp = static_cast<float>(t - 420UL) / 480.0f;
                lookX = static_cast<int16_t>(-sinf(lp * PI_F * 0.5f) * 8.0f);
            } else if (t < 1450UL) {
                float lp = static_cast<float>(t - 900UL) / 550.0f;
                lookX = static_cast<int16_t>(-8.0f + sinf(lp * PI_F * 0.5f) * 16.0f);
            } else if (t < 1780UL) {
                float lp = static_cast<float>(t - 1450UL) / 330.0f;
                lookX = static_cast<int16_t>(8.0f * (1.0f - lp));
            } else if ((t >= 1820UL && t < 1940UL) || (t >= 2000UL && t < 2110UL)) {
                eyeH = 3; // Cute quick double-blink
            }

            drawOpenEyes(display, 27, 25, eyeH, lookX, lookY);
            // Tiny curious mouth
            display.drawRBox(58 + lookX / 3, 47, 12, 3, 1);

            if (t >= AWAKEN_MS) {
                enterStage(Stage::BOOT_GREET, nowMs);
            }
            break;
        }

        case Stage::BOOT_GREET: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.008f) * 2.0f);
            drawHappyArcs(display, static_cast<int16_t>(24 + bob));
            // Cute smiling mouth
            display.drawCircle(64, 34 + bob, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);

            // Floating side mini-hearts
            int16_t hy = static_cast<int16_t>(14 - ((t / 90UL) % 6UL));
            drawHeart(display, 14, hy, 7);
            drawHeart(display, 114, static_cast<int16_t>(hy + 2), 7);

            char greet[28];
            if (t < 1200UL) {
                snprintf(greet, sizeof(greet), "HI! I'M %s", botName_);
            } else {
                snprintf(greet, sizeof(greet), "LET'S PLAY!");
            }
            drawBottomPill(display, greet);

            if (t >= GREET_MS) {
                enterStage(Stage::STEP_TAP1, nowMs);
            }
            break;
        }

        case Stage::STEP_TAP1: {
            drawTopArrow(display, nowMs, false);
            int16_t eyeH = (t % 2900UL > 2760UL) ? 3 : 20;
            // Eyes gaze straight UP at the arrow pointing to the top pad!
            drawOpenEyes(display, 35, 22, eyeH, 0, -5);
            display.drawHLine(59, 46, 10);
            drawBottomPill(display, "TOUCH TOP! (1X)");
            break;
        }

        case Stage::STEP_HOLD: {
            drawTopArrow(display, nowMs, true);
            int16_t eyeH = (t % 2700UL > 2560UL) ? 3 : 19;
            bool holding = lastPressed_ && !waitRelease_ && !holdHandled_;
            if (holding) {
                uint32_t heldMs = nowMs - pressDownMs_;
                int16_t pct = clampI16(static_cast<int16_t>((heldMs * 100UL) / HOLD_PET_MS), 0, 100);
                // Show growing happy squint + progress bar right under top arrow
                drawHappyArcs(display, 33);
                display.drawFrame(24, 17, 80, 5);
                int16_t fw = static_cast<int16_t>((78 * pct) / 100);
                display.drawBox(25, 18, fw, 3);
                drawBottomPill(display, "KEEP HOLDING...");
            } else {
                drawOpenEyes(display, 35, 22, eyeH, 0, -4);
                drawHeart(display, 109, static_cast<int16_t>(26 + static_cast<int16_t>(sinf(static_cast<float>(t) * 0.009f) * 2.0f)), 6);
                drawBottomPill(display, "HOLD TOP TO PET");
            }
            break;
        }

        case Stage::STEP_TAP2: {
            drawTopArrow(display, nowMs, false);
            int16_t lookX = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.0045f) * 5.0f);
            int16_t eyeH = (t % 2600UL > 2460UL) ? 3 : 19;
            drawOpenEyes(display, 34, 22, eyeH, lookX, -2);
            if (tapCount_ == 1) {
                drawBottomPill(display, "TAP AGAIN! (1/2)");
            } else {
                drawBottomPill(display, "TAP 2X: MOODS");
            }
            break;
        }

        case Stage::STEP_TAP4: {
            drawTopArrow(display, nowMs, false);
            int16_t bounce = static_cast<int16_t>(fabsf(sinf(static_cast<float>(t) * 0.009f)) * 2.0f);
            drawOpenEyes(display, static_cast<int16_t>(33 - bounce), 23, 21, 0, -3);
            if (tapCount_ > 0) {
                char prog[24];
                snprintf(prog, sizeof(prog), "KEEP TAPPING! %u/4", static_cast<unsigned>(tapCount_));
                drawBottomPill(display, prog);
            } else if (t >= TAP4_FALLBACK_MS) {
                drawBottomPill(display, "TAP 4X: GAMES", "OR TAP 1X NEXT");
            } else {
                drawBottomPill(display, "TAP 4X: GAMES");
            }
            break;
        }

        case Stage::STEP_MENU_TIP: {
            display.drawRBox(2, 1, SCREEN_WIDTH - 4, 12, 3);
            display.setDrawColor(0);
            display.setFont(u8g2_font_5x7_tf);
            drawCenteredStr(display, 10, "PRO TIPS");
            display.setDrawColor(1);

            display.setFont(u8g2_font_5x7_tf);
            display.drawStr(8, 26, "TAP+HOLD = MENU");
            display.drawStr(8, 38, "3X TAP   = WI-FI");

            // Subtle blinking footer cue
            if ((t / 450UL) % 2UL == 0UL) {
                drawBottomPill(display, "TAP TOP TO START!");
            } else {
                display.drawRFrame(6, 50, SCREEN_WIDTH - 12, 13, 4);
                display.setFont(u8g2_font_5x7_tf);
                drawCenteredStr(display, 59, "TAP TOP TO START!");
            }
            break;
        }

        case Stage::CELEB: {
            int16_t bob = static_cast<int16_t>(sinf(static_cast<float>(t) * 0.015f) * 2.0f);
            if (celebStyle_ == 1) {
                drawHeartEyes(display, static_cast<int16_t>(26 + bob), 12);
            } else if (celebStyle_ == 2) {
                // Cute wink!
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

            if (t >= celebDurationMs_) {
                enterStage(nextStage_, nowMs);
            }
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
