#include "EmotionEngine.h"
#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr int16_t LEFT_EYE_X  = toFixed(40);
constexpr int16_t RIGHT_EYE_X = toFixed(88);
constexpr int16_t EYE_BASE_Y  = toFixed(26);
constexpr int16_t MOUTH_X     = toFixed(64);
constexpr int16_t MOUTH_Y     = toFixed(54);

constexpr uint32_t HUNGRY_IDLE_MS = 90000UL;  // 90s without food -> HUNGRY
constexpr uint32_t SLEEPY_IDLE_MS = 180000UL; // 180s without interaction -> SLEEPY

EyeParams makeShape(int16_t cx,
                    int16_t cy,
                    int16_t w,
                    int16_t h,
                    int16_t r = -1,
                    int16_t slope = 0,
                    int16_t topCover = 0,
                    int16_t botCover = 0) {
    EyeParams e;
    e.centerX           = cx;
    e.centerY           = cy;
    e.width             = toFixed(w);
    e.height            = toFixed(h);
    e.cornerRadius      = (r < 0) ? -1 : toFixed(r);
    e.pupilOffsetX      = 0;
    e.pupilOffsetY      = 0;
    e.topEyelidSlope    = toFixed(slope);
    e.topEyelidCover    = topCover;
    e.bottomEyelidCover = botCover;
    return e;
}
} // namespace

EmotionEngine::EmotionEngine()
    : emotion_(EmotionID::IDLE),
      autoDemo_(false),
      livingMode_(true),
      isBlinking_(false),
      doubleBlinkPending_(false),
      blinkStartMs_(0),
      nextBlinkMs_(0),
      pendingEmotionSwitch_(false),
      queuedEmotion_(EmotionID::IDLE),
      switchApplyMs_(0),
      saccadeX_(0),
      saccadeY_(0),
      extGazeX_(0),
      extGazeY_(0),
      nextSaccadeMs_(0),
      extGazeUntilMs_(0),
      lastUpdateMs_(0),
      lastDemoSwitchMs_(0),
      animPhaseMs_(0),
      winkPhaseMs_(0),
      demoIntervalMs_(DEMO_CYCLE_MS),
      hungryMinutes_(2),
      waterMinutes_(0),
      lastInteractionMs_(0),
      lastFedMs_(0),
      lastWaterMs_(0),
      nextLivingBeatMs_(0),
      headTiltUntilMs_(0),
      headTiltDir_(0),
      reactionActive_(false),
      reactionReturnEmotion_(EmotionID::IDLE),
      reactionUntilMs_(0),
      tapCount_(0),
      lastTapMs_(0),
      shakePendingDizzy_(false),
      angryAfterDizzy_(false),
      shakeUntilMs_(0),
      feedStage_(0),
      feedStageUntilMs_(0),
      specialAnim_(SpecialAnim::NONE),
      specialStage_(0),
      specialStartMs_(0),
      specialUntilMs_(0),
      waterNudgeMs_(0),
      macroActive_(false),
      macroId_(0),
      macroStep_(0),
      macroNextStepMs_(0),
      pomodoroActive_(false),
      pomodoroIsBreak_(false),
      pomodoroHalfNotified_(false),
      pomodoroOneMinNotified_(false),
      pomodoroTotalSec_(0),
      pomodoroEndMs_(0),
      bannerShownAtMs_(0),
      bannerUntilMs_(0),
      bannerDockRight_(false) {
    bannerBuf_[0] = '\0';
    memset(&velEyes_, 0, sizeof(velEyes_));
    memset(&velMouth_, 0, sizeof(velMouth_));
    loadPreset(EmotionID::IDLE, currentEyes_, currentMouth_);
    targetEyes_  = currentEyes_;
    renderEyes_  = currentEyes_;
    targetMouth_ = currentMouth_;
    renderMouth_ = currentMouth_;
}

void EmotionEngine::begin(uint32_t nowMs) {
    lastUpdateMs_      = nowMs;
    lastDemoSwitchMs_  = nowMs;
    lastInteractionMs_ = nowMs;
    lastFedMs_         = nowMs;
    lastWaterMs_       = nowMs;
    nextBlinkMs_       = nowMs + 1800;
    nextSaccadeMs_     = nowMs + 1200;
    nextLivingBeatMs_  = nowMs + 5500;
    applyEmotionDirect(EmotionID::IDLE);
    currentEyes_  = targetEyes_;
    renderEyes_   = currentEyes_;
    currentMouth_ = targetMouth_;
    renderMouth_  = currentMouth_;
}

void EmotionEngine::applyEmotionDirect(EmotionID id) {
    if (static_cast<uint8_t>(id) >= static_cast<uint8_t>(EmotionID::COUNT)) {
        id = EmotionID::IDLE;
    }
    if (id == EmotionID::WINK) {
        winkPhaseMs_ = 0;
    }
    emotion_ = id;
    loadPreset(id, targetEyes_, targetMouth_);
}

void EmotionEngine::setEmotion(EmotionID id) {
    if (static_cast<uint8_t>(id) >= static_cast<uint8_t>(EmotionID::COUNT)) {
        id = EmotionID::IDLE;
    }
    macroActive_       = false;
    reactionActive_    = false;
    shakePendingDizzy_ = false;
    angryAfterDizzy_   = false;
    feedStage_         = 0;
    specialAnim_       = SpecialAnim::NONE;
    specialStage_      = 0;

    // Immediate snappy transitions for urgent states or if already blinking
    bool urgent = (id == EmotionID::SURPRISED || id == EmotionID::DIZZY ||
                   id == EmotionID::EATING    || id == EmotionID::ANGRY ||
                   id == emotion_             || isBlinking_);
    if (urgent) {
        pendingEmotionSwitch_ = false;
        applyEmotionDirect(id);
    } else {
        // Organic blink-through transition: blink shut, then morph into new mood
        isBlinking_           = true;
        blinkStartMs_         = lastUpdateMs_;
        pendingEmotionSwitch_ = true;
        queuedEmotion_        = id;
        switchApplyMs_        = lastUpdateMs_ + 70UL;
    }
}

void EmotionEngine::nextEmotion() {
    // Skip EATING (triggered via feed action) during manual cycle
    uint8_t next = static_cast<uint8_t>(emotion_) + 1;
    if (next >= static_cast<uint8_t>(EmotionID::EATING)) {
        next = 0;
    }
    setEmotion(static_cast<EmotionID>(next));
}

void EmotionEngine::triggerReaction(EmotionID id, uint16_t durationMs) {
    if (!reactionActive_) {
        reactionReturnEmotion_ = emotion_;
    }
    macroActive_          = false;
    pendingEmotionSwitch_ = false;
    applyEmotionDirect(id);
    reactionActive_  = true;
    reactionUntilMs_ = lastUpdateMs_ + durationMs;
}

void EmotionEngine::triggerTap() {
    int8_t dirX = (random(0, 2) == 0) ? 1 : -1;
    int8_t dirY = (random(0, 2) == 0) ? 1 : -1;
    triggerDirectionalTap(dirX, dirY);
}

void EmotionEngine::triggerDirectionalTap(int8_t dirX, int8_t dirY) {
    notifyInteraction();
    constexpr uint32_t TAP_COMBO_WINDOW_MS = 2500UL;
    if (lastUpdateMs_ - lastTapMs_ > TAP_COMBO_WINDOW_MS) {
        tapCount_ = 0;
    }
    lastTapMs_ = lastUpdateMs_;
    if (tapCount_ < 255) {
        ++tapCount_;
    }

    if (dirX > 0) dirX = 1;
    else if (dirX < 0) dirX = -1;
    if (dirY > 0) dirY = 1;
    else if (dirY < 0) dirY = -1;
    if (dirX == 0 && dirY == 0) dirX = 1;

    // Soft-jelly directional recoil: inject both position kick and spring velocity
    int16_t magX = (tapCount_ == 1) ? 4 : (tapCount_ == 2 ? 7 : 10);
    int16_t magY = (tapCount_ == 1) ? 3 : 5;

    int16_t joltX = toFixed(magX * dirX);
    int16_t joltY = toFixed(magY * dirY);

    currentEyes_.left.centerX  += joltX;
    currentEyes_.right.centerX += joltX;
    currentEyes_.left.centerY  += joltY;
    currentEyes_.right.centerY += joltY;
    currentMouth_.centerX      += joltX / 2;
    currentMouth_.centerY      += joltY / 2;

    velEyes_.left.centerX      += joltX / 2;
    velEyes_.right.centerX     += joltX / 2;
    velEyes_.left.centerY      += joltY / 2;
    velEyes_.right.centerY     += joltY / 2;
    velMouth_.centerX          += joltX / 4;
    velMouth_.centerY          += joltY / 4;

    if (tapCount_ == 1) {
        triggerReaction(EmotionID::SURPRISED, 1500);
    } else if (tapCount_ == 2) {
        triggerReaction(EmotionID::SURPRISED, 1600);
        triggerBlink();
    } else if (tapCount_ == 3) {
        triggerReaction(EmotionID::SUS, 1800);
    } else {
        triggerReaction(EmotionID::ANGRY, 2800);
    }

    // Curious counter-glance toward the direction the boop came from
    extGazeX_       = toFixed(static_cast<int16_t>(-dirX * 10));
    extGazeY_       = toFixed(static_cast<int16_t>(-dirY * 6));
    extGazeUntilMs_ = lastUpdateMs_ + 1100UL;
}

void EmotionEngine::triggerShake() {
    notifyInteraction();
    bool wasSleeping      = (emotion_ == EmotionID::SLEEPY ||
                             (reactionActive_ && reactionReturnEmotion_ == EmotionID::SLEEPY));
    feedStage_            = 0;
    specialAnim_          = SpecialAnim::NONE;
    specialStage_         = 0;
    pendingEmotionSwitch_ = false;
    shakePendingDizzy_    = true;
    angryAfterDizzy_      = wasSleeping;
    shakeUntilMs_         = lastUpdateMs_ + 1600UL;
    triggerReaction(EmotionID::SURPRISED, 4600);
    if (wasSleeping) {
        reactionReturnEmotion_ = EmotionID::IDLE;
    }
}

void EmotionEngine::triggerFeed() {
    notifyInteraction();
    lastFedMs_            = lastUpdateMs_;
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    specialAnim_          = SpecialAnim::NONE;
    specialStage_         = 0;
    pendingEmotionSwitch_ = false;
    feedStage_            = 1;
    feedStageUntilMs_     = lastUpdateMs_ + 850UL;
    applyEmotionDirect(EmotionID::EATING);
    showBannerText("NOM...", 850);
}

void EmotionEngine::triggerWaterReminder() {
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    pendingEmotionSwitch_ = false;
    specialAnim_          = SpecialAnim::WATER_REMIND;
    specialStage_         = 1;
    specialStartMs_       = lastUpdateMs_;
    specialUntilMs_       = lastUpdateMs_ + 45000UL;
    waterNudgeMs_         = lastUpdateMs_ + 15000UL;
    applyEmotionDirect(EmotionID::IDLE);
    extGazeX_             = toFixed(6);
    extGazeY_             = toFixed(2);
    extGazeUntilMs_       = lastUpdateMs_ + 5000UL;
    showBannerText("DRINK H2O!", 4000, false);
}

void EmotionEngine::triggerDrink() {
    notifyInteraction();
    lastWaterMs_          = lastUpdateMs_;
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    pendingEmotionSwitch_ = false;
    specialAnim_          = SpecialAnim::WATER_DRINK;
    specialStage_         = 1;
    specialStartMs_       = lastUpdateMs_;
    specialUntilMs_       = lastUpdateMs_ + 1600UL;
    applyEmotionDirect(EmotionID::HAPPY);
    extGazeX_             = toFixed(5);
    extGazeY_             = toFixed(2);
    extGazeUntilMs_       = lastUpdateMs_ + 1600UL;
    showBannerText("GULP!", 1450, false);
}

void EmotionEngine::triggerGentleWake() {
    notifyInteraction();
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    pendingEmotionSwitch_ = false;
    specialAnim_          = SpecialAnim::WAKE_YAWN;
    specialStage_         = 1; // 1=stir(0..550), 2=yawn(550..1650), 3=groggy blink(1650..3000), 4=happy(3000..4850)
    specialStartMs_       = lastUpdateMs_;
    specialUntilMs_       = lastUpdateMs_ + 550UL;
    applyEmotionDirect(EmotionID::SLEEPY);
}

void EmotionEngine::triggerKaraoke(bool on, const char* title) {
    if (!on) {
        if (specialAnim_ == SpecialAnim::KARAOKE) {
            specialAnim_  = SpecialAnim::NONE;
            specialStage_ = 0;
            clearGaze();
            setEmotion(EmotionID::IDLE);
        }
        return;
    }
    notifyInteraction();
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    pendingEmotionSwitch_ = false;
    specialAnim_          = SpecialAnim::KARAOKE;
    specialStage_         = 0;
    specialStartMs_       = lastUpdateMs_;
    specialUntilMs_       = lastUpdateMs_ + 3600UL;
    setAutoDemo(false);
    applyEmotionDirect(EmotionID::HAPPY);
    if (title != nullptr && title[0] != '\0') {
        char buf[BANNER_BUF_SIZE];
        snprintf(buf, sizeof(buf), "~ %.20s", title);
        showBannerText(buf, 3400, false);
    } else {
        showBannerText("LA LA LA~", 2200, false);
    }
}

void EmotionEngine::triggerBatteryAnim(BatteryState state) {
    if (state != BatteryState::LOW_BATTERY && state != BatteryState::FULL) return;
    macroActive_          = false;
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    pendingEmotionSwitch_ = false;
    specialStage_         = 1;
    specialStartMs_       = lastUpdateMs_;
    specialUntilMs_       = lastUpdateMs_ + 4600UL;
    extGazeX_             = toFixed(11);
    extGazeY_             = toFixed(2);
    extGazeUntilMs_       = lastUpdateMs_ + 4600UL;
    if (state == BatteryState::LOW_BATTERY) {
        specialAnim_ = SpecialAnim::BATT_LOW;
        applyEmotionDirect(EmotionID::CRYING);
        showBannerText("LOW BATT!", 3800, false);
    } else {
        specialAnim_ = SpecialAnim::BATT_FULL;
        applyEmotionDirect(EmotionID::HAPPY);
        showBannerText("100% FULL!", 3800, false);
    }
}

void EmotionEngine::notifyInteraction() {
    lastInteractionMs_ = lastUpdateMs_;
}

void EmotionEngine::setGaze(float x, float y) {
    if (x < -1.0f) x = -1.0f;
    if (x >  1.0f) x =  1.0f;
    if (y < -1.0f) y = -1.0f;
    if (y >  1.0f) y =  1.0f;

    // Exaggerated tilt gaze (+/-16px horizontal, +/-10px vertical)
    extGazeX_       = static_cast<int16_t>(x * toFixed(16));
    extGazeY_       = static_cast<int16_t>(y * toFixed(10));
    extGazeUntilMs_ = lastUpdateMs_ + 3000UL;
}

void EmotionEngine::clearGaze() {
    extGazeX_       = 0;
    extGazeY_       = 0;
    extGazeUntilMs_ = 0;
    targetEyes_.left.pupilOffsetX  = 0;
    targetEyes_.left.pupilOffsetY  = 0;
    targetEyes_.right.pupilOffsetX = 0;
    targetEyes_.right.pupilOffsetY = 0;
    targetMouth_.pupilOffsetX      = 0;
    targetMouth_.pupilOffsetY      = 0;
}

void EmotionEngine::triggerBlink() {
    if (!isBlinking_) {
        isBlinking_   = true;
        blinkStartMs_ = lastUpdateMs_;
    }
}

void EmotionEngine::showBannerText(const char* msg, uint16_t durationMs, bool dockRight) {
    if (msg == nullptr) {
        bannerBuf_[0] = '\0';
        bannerUntilMs_ = 0;
        bannerDockRight_ = false;
        return;
    }
    strncpy(bannerBuf_, msg, BANNER_BUF_SIZE - 1);
    bannerBuf_[BANNER_BUF_SIZE - 1] = '\0';
    bannerShownAtMs_ = lastUpdateMs_;
    bannerUntilMs_   = lastUpdateMs_ + durationMs;
    bannerDockRight_ = dockRight;
}

void EmotionEngine::setAutoDemo(bool enabled) {
    autoDemo_         = enabled;
    lastDemoSwitchMs_ = lastUpdateMs_;
}

void EmotionEngine::setLivingMode(bool enabled) {
    livingMode_        = enabled;
    nextLivingBeatMs_  = lastUpdateMs_ + 4000UL;
    lastInteractionMs_ = lastUpdateMs_;
    lastFedMs_         = lastUpdateMs_;
}

void EmotionEngine::setDemoIntervalMs(uint16_t ms) {
    if (ms < 1500)  ms = 1500;
    if (ms > 15000) ms = 15000;
    demoIntervalMs_ = ms;
}

void EmotionEngine::setHungryIntervalMin(uint16_t minutes) {
    if (minutes > 120) minutes = 120;
    hungryMinutes_ = minutes;
    lastFedMs_     = lastUpdateMs_;
}

void EmotionEngine::setWaterIntervalMin(uint16_t minutes) {
    if (minutes > 240) minutes = 240;
    waterMinutes_ = minutes;
    lastWaterMs_  = lastUpdateMs_;
}

void EmotionEngine::playMacro(uint8_t macroId) {
    notifyInteraction();
    if (macroId > 5) macroId = 0;
    if (macroId == 0) {
        triggerGentleWake();
        return;
    }
    reactionActive_       = false;
    shakePendingDizzy_    = false;
    angryAfterDizzy_      = false;
    feedStage_            = 0;
    specialAnim_          = SpecialAnim::NONE;
    specialStage_         = 0;
    pendingEmotionSwitch_ = false;
    macroActive_          = true;
    macroId_              = macroId;
    macroStep_            = 0;
    macroNextStepMs_      = lastUpdateMs_;
    advanceMacro(lastUpdateMs_);
}

void EmotionEngine::startPomodoro(uint16_t focusMinutes) {
    notifyInteraction();
    if (focusMinutes < 1)   focusMinutes = 1;
    if (focusMinutes > 180) focusMinutes = 180;
    pomodoroActive_         = true;
    pomodoroIsBreak_        = false;
    pomodoroHalfNotified_   = (focusMinutes < 10);
    pomodoroOneMinNotified_ = (focusMinutes < 3);
    pomodoroTotalSec_       = static_cast<uint32_t>(focusMinutes) * 60UL;
    pomodoroEndMs_          = lastUpdateMs_ + pomodoroTotalSec_ * 1000UL;
    specialAnim_            = SpecialAnim::NONE;
    setAutoDemo(false);
    setEmotion(EmotionID::IDLE);

    char msg[BANNER_BUF_SIZE];
    snprintf(msg, sizeof(msg), "FOCUS %u:00", static_cast<unsigned>(focusMinutes));
    showBannerText(msg, 2400);
}

void EmotionEngine::stopPomodoro() {
    if (pomodoroActive_) {
        pomodoroActive_  = false;
        pomodoroIsBreak_ = false;
        showBannerText("TIMER STOPPED", 1500);
    }
}

uint32_t EmotionEngine::getPomodoroRemainingSec() const {
    if (!pomodoroActive_) return 0;
    int32_t remMs = static_cast<int32_t>(pomodoroEndMs_ - lastUpdateMs_);
    if (remMs <= 0) return 0;
    return static_cast<uint32_t>((remMs + 999) / 1000);
}

RenderExtras EmotionEngine::getRenderExtras() const {
    RenderExtras ex{};
    ex.specialAnim      = specialAnim_;
    ex.specialElapsedMs = (specialAnim_ != SpecialAnim::NONE)
                              ? static_cast<uint16_t>(lastUpdateMs_ - specialStartMs_)
                              : 0;
    ex.pomodoroActive   = pomodoroActive_;
    ex.pomodoroIsBreak  = pomodoroIsBreak_;
    ex.pomodoroRemSec   = getPomodoroRemainingSec();
    if (pomodoroActive_ && pomodoroTotalSec_ > 0) {
        uint32_t done = (ex.pomodoroRemSec < pomodoroTotalSec_)
                            ? (pomodoroTotalSec_ - ex.pomodoroRemSec)
                            : 0;
        ex.pomodoroPct = static_cast<uint8_t>((done * 100UL) / pomodoroTotalSec_);
    } else {
        ex.pomodoroPct = 0;
    }
    return ex;
}

const char* EmotionEngine::getBannerText() const {
    if (bannerBuf_[0] == '\0') return nullptr;
    if (static_cast<int32_t>(lastUpdateMs_ - bannerUntilMs_) >= 0) return nullptr;
    return bannerBuf_;
}

uint16_t EmotionEngine::getBannerElapsedMs() const {
    if (bannerBuf_[0] == '\0') return 0;
    uint32_t elapsed = lastUpdateMs_ - bannerShownAtMs_;
    return (elapsed > 60000UL) ? 60000U : static_cast<uint16_t>(elapsed);
}

uint16_t EmotionEngine::getBannerRemainingMs() const {
    if (bannerBuf_[0] == '\0') return 0;
    int32_t rem = static_cast<int32_t>(bannerUntilMs_ - lastUpdateMs_);
    if (rem <= 0) return 0;
    return (rem > 60000L) ? 60000U : static_cast<uint16_t>(rem);
}

void EmotionEngine::advanceMacro(uint32_t nowMs) {
    if (!macroActive_ || static_cast<int32_t>(nowMs - macroNextStepMs_) < 0) {
        return;
    }

    switch (macroId_) {
        case 0: // Wake Up
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::SLEEPY);
                macroNextStepMs_ = nowMs + 900UL;
            } else if (macroStep_ == 1) {
                triggerBlink();
                applyEmotionDirect(EmotionID::SURPRISED);
                macroNextStepMs_ = nowMs + 900UL;
            } else if (macroStep_ == 2) {
                applyEmotionDirect(EmotionID::HAPPY);
                macroNextStepMs_ = nowMs + 1500UL;
            } else {
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;

        case 1: // Tsundere
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::ANGRY);
                macroNextStepMs_ = nowMs + 1000UL;
            } else if (macroStep_ == 1) {
                applyEmotionDirect(EmotionID::SUS);
                macroNextStepMs_ = nowMs + 1000UL;
            } else if (macroStep_ == 2) {
                applyEmotionDirect(EmotionID::LOVE);
                macroNextStepMs_ = nowMs + 1800UL;
            } else {
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;

        case 2: // Sugar Rush
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::HAPPY);
                macroNextStepMs_ = nowMs + 900UL;
            } else if (macroStep_ == 1) {
                shakePendingDizzy_ = true;
                shakeUntilMs_      = nowMs + 1600UL;
                applyEmotionDirect(EmotionID::SURPRISED);
                macroNextStepMs_ = nowMs + 4800UL;
            } else if (macroStep_ == 2) {
                shakePendingDizzy_ = false;
                reactionActive_    = false;
                applyEmotionDirect(EmotionID::SLEEPY);
                macroNextStepMs_ = nowMs + 1500UL;
            } else {
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;

        case 3: // Sus Scan
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::SUS);
                setGaze(-1.0f, 0.0f);
                macroNextStepMs_ = nowMs + 800UL;
            } else if (macroStep_ == 1) {
                setGaze(1.0f, 0.0f);
                macroNextStepMs_ = nowMs + 800UL;
            } else {
                triggerBlink();
                clearGaze();
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;

        case 4: // Cheer
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::HAPPY);
                showBannerText("YAY!", 1000, false);
                macroNextStepMs_ = nowMs + 1050UL;
            } else if (macroStep_ == 1) {
                applyEmotionDirect(EmotionID::LOVE);
                showBannerText("WOOHOO!", 1100, false);
                macroNextStepMs_ = nowMs + 1150UL;
            } else if (macroStep_ == 2) {
                applyEmotionDirect(EmotionID::WINK);
                macroNextStepMs_ = nowMs + 1100UL;
            } else {
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;

        default: // 5: Peek
            if (macroStep_ == 0) {
                applyEmotionDirect(EmotionID::SHY);
                setGaze(-1.0f, 0.25f);
                showBannerText("PSST...", 900, true);
                macroNextStepMs_ = nowMs + 950UL;
            } else if (macroStep_ == 1) {
                applyEmotionDirect(EmotionID::SURPRISED);
                setGaze(1.0f, -0.25f);
                macroNextStepMs_ = nowMs + 850UL;
            } else if (macroStep_ == 2) {
                clearGaze();
                applyEmotionDirect(EmotionID::HAPPY);
                showBannerText("BOO!", 1000, false);
                macroNextStepMs_ = nowMs + 1150UL;
            } else {
                applyEmotionDirect(EmotionID::IDLE);
                macroActive_      = false;
                lastDemoSwitchMs_ = nowMs;
            }
            break;
    }

    ++macroStep_;
}

void EmotionEngine::updateLivingBehavior(uint32_t nowMs) {
    if (!livingMode_ || autoDemo_ || reactionActive_ || macroActive_ ||
        feedStage_ != 0 || specialAnim_ != SpecialAnim::NONE ||
        pomodoroActive_ || shakePendingDizzy_) {
        return;
    }

    // Hydration reminder (0 = Off)
    if (waterMinutes_ > 0 && emotion_ == EmotionID::IDLE &&
        (nowMs - lastWaterMs_ >= static_cast<uint32_t>(waterMinutes_) * 60000UL)) {
        triggerWaterReminder();
        return;
    }

    // Drift to HUNGRY if not fed for the configured interval (0 = Off)
    if (hungryMinutes_ > 0 && emotion_ == EmotionID::IDLE &&
        (nowMs - lastFedMs_ >= static_cast<uint32_t>(hungryMinutes_) * 60000UL)) {
        setEmotion(EmotionID::HUNGRY);
        showBannerText("FEED ME?", 2500);
        return;
    }

    // Drift to SLEEPY if ignored for 180s
    if (emotion_ == EmotionID::IDLE && (nowMs - lastInteractionMs_ >= SLEEPY_IDLE_MS)) {
        triggerReaction(EmotionID::SURPRISED, 1100);
        reactionReturnEmotion_ = EmotionID::SLEEPY;
        return;
    }

    // Clear temporary head-tilt when expired
    if (headTiltDir_ != 0 && static_cast<int32_t>(nowMs - headTiltUntilMs_) >= 0) {
        headTiltDir_ = 0;
    }

    // Spontaneous personality micro-beats in IDLE
    if (emotion_ == EmotionID::IDLE &&
        static_cast<int32_t>(nowMs - nextLivingBeatMs_) >= 0) {
        nextLivingBeatMs_ = nowMs + static_cast<uint32_t>(random(5500, 10500));
        long roll = random(0, 100);
        if (roll < 14) {
            triggerReaction(EmotionID::WINK, 1600);
        } else if (roll < 28) {
            triggerReaction(EmotionID::HAPPY, 1800);
        } else if (roll < 62) {
            headTiltDir_     = (random(0, 2) == 0) ? -1 : 1;
            headTiltUntilMs_ = nowMs + 1900UL;
        }
    }
}

bool EmotionEngine::isWinkClosed() const {
    if (emotion_ != EmotionID::WINK) return false;
    uint16_t cyc = winkPhaseMs_ % 2200U;
    return (cyc >= 160U && cyc < 860U);
}

void EmotionEngine::update(uint32_t nowMs) {
    uint16_t dt = static_cast<uint16_t>(nowMs - lastUpdateMs_);
    lastUpdateMs_ = nowMs;
    animPhaseMs_  = static_cast<uint16_t>(animPhaseMs_ + dt);
    winkPhaseMs_  = static_cast<uint16_t>(winkPhaseMs_ + dt);

    // Execute queued blink-through emotion swap at blink peak (~70ms)
    if (pendingEmotionSwitch_ && static_cast<int32_t>(nowMs - switchApplyMs_) >= 0) {
        pendingEmotionSwitch_ = false;
        applyEmotionDirect(queuedEmotion_);
    }

    // Advance multi-beat feeding sequence: NOM... -> CRUNCH! -> NOM NOM! -> LOVE -> IDLE
    if (feedStage_ != 0 && static_cast<int32_t>(nowMs - feedStageUntilMs_) >= 0) {
        if (feedStage_ == 1) {
            feedStage_        = 2;
            feedStageUntilMs_ = nowMs + 850UL;
            showBannerText("CRUNCH!", 850);
        } else if (feedStage_ == 2) {
            feedStage_        = 3;
            feedStageUntilMs_ = nowMs + 900UL;
            showBannerText("NOM NOM!", 900);
        } else if (feedStage_ == 3) {
            feedStage_        = 4;
            feedStageUntilMs_ = nowMs + 2800UL;
            applyEmotionDirect(EmotionID::LOVE);
            showBannerText("YUM! <3", 2000, true);
        } else {
            feedStage_ = 0;
            setEmotion(EmotionID::IDLE);
        }
    }

    // Special procedural animation state machine (water glass, yawn wake, battery buddy)
    if (specialAnim_ != SpecialAnim::NONE) {
        if (specialAnim_ == SpecialAnim::WATER_REMIND) {
            if (static_cast<int32_t>(nowMs - specialUntilMs_) >= 0) {
                specialAnim_ = SpecialAnim::NONE;
                lastWaterMs_ = nowMs;
                setEmotion(EmotionID::IDLE);
            } else if (static_cast<int32_t>(nowMs - waterNudgeMs_) >= 0) {
                waterNudgeMs_   = nowMs + 15000UL;
                extGazeX_       = toFixed(7);
                extGazeY_       = toFixed(2);
                extGazeUntilMs_ = nowMs + 4000UL;
                showBannerText("SIP WATER!", 3500, false);
            }
        } else if (specialAnim_ == SpecialAnim::WATER_DRINK) {
            if (static_cast<int32_t>(nowMs - specialUntilMs_) >= 0) {
                if (specialStage_ == 1) {
                    specialStage_   = 2;
                    specialUntilMs_ = nowMs + 2100UL;
                    applyEmotionDirect(EmotionID::LOVE);
                    showBannerText("AHH! <3", 1900, false);
                } else {
                    specialAnim_  = SpecialAnim::NONE;
                    specialStage_ = 0;
                    setEmotion(EmotionID::IDLE);
                }
            }
        } else if (specialAnim_ == SpecialAnim::WAKE_YAWN) {
            if (static_cast<int32_t>(nowMs - specialUntilMs_) >= 0) {
                if (specialStage_ == 1) {
                    // Phase 2: Stretch upward & big yawn (550..1650ms)
                    specialStage_   = 2;
                    specialUntilMs_ = nowMs + 1100UL;
                    showBannerText("YAAWN~", 1050, false);
                } else if (specialStage_ == 2) {
                    // Phase 3: Groggy open & slow double blink (1650..3000ms)
                    specialStage_   = 3;
                    specialUntilMs_ = nowMs + 1350UL;
                    applyEmotionDirect(EmotionID::IDLE);
                    triggerBlink();
                    doubleBlinkPending_ = true;
                    headTiltDir_        = 1;
                    headTiltUntilMs_    = nowMs + 1250UL;
                } else if (specialStage_ == 3) {
                    // Phase 4: Bright cheerful morning wake (3000..4850ms)
                    specialStage_   = 4;
                    specialUntilMs_ = nowMs + 1850UL;
                    headTiltDir_    = 0;
                    applyEmotionDirect(EmotionID::HAPPY);
                    showBannerText("MORNING!", 1750, false);
                } else {
                    specialAnim_  = SpecialAnim::NONE;
                    specialStage_ = 0;
                    setEmotion(EmotionID::IDLE);
                }
            }
        } else if (specialAnim_ == SpecialAnim::KARAOKE) {
            // Alternate joyful singing squints and sparkly wide eyes on a gentle phrase loop
            if (static_cast<int32_t>(nowMs - specialUntilMs_) >= 0) {
                specialUntilMs_ = nowMs + 3400UL;
                specialStage_   = static_cast<uint8_t>((specialStage_ + 1) & 0x01U);
                applyEmotionDirect(specialStage_ == 0 ? EmotionID::HAPPY : EmotionID::IDLE);
            }
        } else if (specialAnim_ == SpecialAnim::BATT_LOW ||
                   specialAnim_ == SpecialAnim::BATT_FULL) {
            if (static_cast<int32_t>(nowMs - specialUntilMs_) >= 0) {
                specialAnim_  = SpecialAnim::NONE;
                specialStage_ = 0;
                setEmotion(EmotionID::IDLE);
            }
        }
    }

    // Pomodoro live reminders + automatic 5-min Break transition
    if (pomodoroActive_) {
        uint32_t remSec = getPomodoroRemainingSec();
        if (remSec == 0) {
            if (!pomodoroIsBreak_) {
                pomodoroIsBreak_        = true;
                pomodoroTotalSec_       = 300UL;
                pomodoroEndMs_          = nowMs + 300000UL;
                pomodoroHalfNotified_   = true;
                pomodoroOneMinNotified_ = false;
                triggerReaction(EmotionID::HAPPY, 3600);
                triggerBlink();
                showBannerText("BREAK 5:00!", 3600);
            } else {
                pomodoroActive_  = false;
                pomodoroIsBreak_ = false;
                triggerReaction(EmotionID::WINK, 3000);
                showBannerText("READY!", 3000);
            }
        } else if (!pomodoroIsBreak_) {
            if (!pomodoroHalfNotified_ && pomodoroTotalSec_ >= 600UL &&
                remSec <= pomodoroTotalSec_ / 2UL) {
                pomodoroHalfNotified_ = true;
                triggerReaction(EmotionID::HAPPY, 1800);
                showBannerText("HALFWAY!", 2200);
            } else if (!pomodoroOneMinNotified_ && pomodoroTotalSec_ >= 180UL &&
                       remSec <= 60UL) {
                pomodoroOneMinNotified_ = true;
                showBannerText("1 MIN LEFT!", 2200);
            }
        }
    }

    // Non-blocking emote macro playback
    advanceMacro(nowMs);

    // Handle active IMU shake burst before transitioning into DIZZY (and ANGRY if woken from sleep!)
    if (shakePendingDizzy_) {
        if (static_cast<int32_t>(nowMs - shakeUntilMs_) < 0) {
            int16_t sx = toFixed(static_cast<int16_t>(random(-10, 11)));
            int16_t sy = toFixed(static_cast<int16_t>(random(-6, 7)));
            currentEyes_.left.centerX  = targetEyes_.left.centerX + sx;
            currentEyes_.right.centerX = targetEyes_.right.centerX + sx;
            currentEyes_.left.centerY  = targetEyes_.left.centerY + sy;
            currentEyes_.right.centerY = targetEyes_.right.centerY + sy;
            currentMouth_.centerX      = targetMouth_.centerX + (sx / 2);
            currentMouth_.centerY      = targetMouth_.centerY + (sy / 2);
        } else {
            shakePendingDizzy_ = false;
            if (macroActive_) {
                angryAfterDizzy_ = false;
                applyEmotionDirect(EmotionID::DIZZY);
            } else if (angryAfterDizzy_) {
                triggerReaction(EmotionID::DIZZY, 2300);
            } else {
                triggerReaction(EmotionID::DIZZY, 3000);
            }
        }
    }

    // Expire temporary IMU/event reaction back to resting emotion with a blink
    if (reactionActive_ && static_cast<int32_t>(nowMs - reactionUntilMs_) >= 0) {
        if (angryAfterDizzy_ && emotion_ == EmotionID::DIZZY) {
            angryAfterDizzy_ = false;
            applyEmotionDirect(EmotionID::ANGRY);
            reactionUntilMs_ = nowMs + 2800UL;
            showBannerText("HEY! >:(", 2200, false);
        } else {
            reactionActive_  = false;
            angryAfterDizzy_ = false;
            applyEmotionDirect(reactionReturnEmotion_);
            triggerBlink();
        }
    }

    // Auto-demo cycling (or Living autonomous personality)
    if (autoDemo_ && !reactionActive_ && !macroActive_ && feedStage_ == 0 &&
        specialAnim_ == SpecialAnim::NONE &&
        (nowMs - lastDemoSwitchMs_ >= demoIntervalMs_)) {
        lastDemoSwitchMs_ = nowMs;
        nextEmotion();
    } else {
        updateLivingBehavior(nowMs);
    }

    updateSaccade(nowMs);
    updateBlink(nowMs);

    // 2nd-order spring physics update
    springStepAll();
    composeRenderEyes(nowMs);
}

void EmotionEngine::loadPreset(EmotionID id, EyePair& outEyes, EyeParams& outMouth) const {
    switch (id) {
        case EmotionID::IDLE:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y, 26, 36);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y, 26, 36);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,    16, 4);
            break;

        case EmotionID::HAPPY:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y - toFixed(3), 30, 22);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y - toFixed(3), 30, 22);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y - toFixed(1),    24, 12);
            break;

        case EmotionID::ANGRY:
            outEyes.left  = makeShape(LEFT_EYE_X + toFixed(3),  EYE_BASE_Y + toFixed(2), 26, 26, 6, 9, 60, 0);
            outEyes.right = makeShape(RIGHT_EYE_X - toFixed(3), EYE_BASE_Y + toFixed(2), 26, 26, 6, 9, 60, 0);
            outMouth      = makeShape(MOUTH_X, MOUTH_Y, 22, 3);
            break;

        case EmotionID::SUS:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y + toFixed(2), 28, 22, 6, 0, 105, 18);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y,              28, 30, 8, -3, 45, 0);
            outEyes.left.pupilOffsetX  = toFixed(6);
            outEyes.right.pupilOffsetX = toFixed(6);
            outMouth      = makeShape(MOUTH_X + toFixed(2), MOUTH_Y, 12, 3);
            break;

        case EmotionID::LOVE:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y, 30, 30);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y, 30, 30);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,    18, 6);
            break;

        case EmotionID::SURPRISED:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y - toFixed(4), 28, 40);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y - toFixed(4), 28, 40);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y + toFixed(1),    12, 12);
            break;

        case EmotionID::DIZZY:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y, 30, 30);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y, 30, 30);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,    22, 6);
            break;

        case EmotionID::SLEEPY:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y + toFixed(6), 28, 22, 6, -4, 150, 20);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y + toFixed(6), 28, 22, 6, -4, 150, 20);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y + toFixed(1),    8, 3);
            break;

        case EmotionID::CRYING:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y + toFixed(2), 28, 28, 8, -8, 55, 15);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y + toFixed(2), 28, 28, 8, -8, 55, 15);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y + toFixed(2),    18, 5);
            break;

        case EmotionID::WINK:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y, 26, 36);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y, 26, 36);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,    18, 6);
            break;

        case EmotionID::SHY:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y + toFixed(2), 26, 24, 9, -4, 85, 20);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y + toFixed(2), 26, 24, 9, -4, 85, 20);
            outEyes.left.pupilOffsetY  = toFixed(3);
            outEyes.right.pupilOffsetY = toFixed(3);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y + toFixed(1),    14, 5);
            break;

        case EmotionID::HUNGRY:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y,              28, 34, 12, -6, 20, 0);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y,              28, 34, 12, -6, 20, 0);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y + toFixed(1),    11, 10);
            break;

        case EmotionID::EATING:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y - toFixed(2), 30, 20);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y - toFixed(2), 30, 20);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,                 14, 9);
            break;

        default:
            outEyes.left  = makeShape(LEFT_EYE_X,  EYE_BASE_Y, 26, 36);
            outEyes.right = makeShape(RIGHT_EYE_X, EYE_BASE_Y, 26, 36);
            outMouth      = makeShape(MOUTH_X,     MOUTH_Y,    16, 4);
            break;
    }
}

void EmotionEngine::updateBlink(uint32_t nowMs) {
    if (!isBlinking_) {
        if (emotion_ != EmotionID::DIZZY && emotion_ != EmotionID::EATING &&
            !isWinkClosed() &&
            static_cast<int32_t>(nowMs - nextBlinkMs_) >= 0) {
            isBlinking_         = true;
            blinkStartMs_       = nowMs;
            doubleBlinkPending_ = (random(0, 100) < 22);
        }
    } else if (nowMs - blinkStartMs_ >= BLINK_DURATION_MS) {
        isBlinking_ = false;
        if (doubleBlinkPending_) {
            doubleBlinkPending_ = false;
            nextBlinkMs_ = nowMs + 160;
        } else {
            nextBlinkMs_ = nowMs + static_cast<uint32_t>(
                random(BLINK_INTERVAL_MIN_MS, BLINK_INTERVAL_MAX_MS));
        }
    }
}

void EmotionEngine::updateSaccade(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - nextSaccadeMs_) >= 0) {
        nextSaccadeMs_ = nowMs + static_cast<uint32_t>(
            random(SACCADE_MIN_MS, SACCADE_MAX_MS));

        if (emotion_ == EmotionID::IDLE) {
            if (random(0, 10) < 4) {
                saccadeX_ = 0;
                saccadeY_ = 0;
            } else {
                saccadeX_ = toFixed(static_cast<int16_t>(random(-10, 11)));
                saccadeY_ = toFixed(static_cast<int16_t>(random(-5, 6)));
            }
        } else if (emotion_ == EmotionID::SUS) {
            saccadeX_ = (random(0, 2) == 0) ? toFixed(7) : toFixed(-7);
            saccadeY_ = 0;
        } else if (emotion_ == EmotionID::HUNGRY) {
            // Glance down-right toward the bobbing treat!
            saccadeX_ = (random(0, 3) == 0) ? toFixed(2) : toFixed(7);
            saccadeY_ = toFixed(4);
        } else {
            saccadeX_ = 0;
            saccadeY_ = 0;
        }
    }

    bool useExtGaze = static_cast<int32_t>(extGazeUntilMs_ - nowMs) > 0;
    int16_t gx = useExtGaze ? extGazeX_ : saccadeX_;
    int16_t gy = useExtGaze ? extGazeY_ : saccadeY_;

    if (emotion_ == EmotionID::IDLE || emotion_ == EmotionID::SUS ||
        emotion_ == EmotionID::ANGRY || emotion_ == EmotionID::SURPRISED ||
        emotion_ == EmotionID::HUNGRY || useExtGaze) {
        targetEyes_.left.pupilOffsetX  = gx;
        targetEyes_.left.pupilOffsetY  = gy;
        targetEyes_.right.pupilOffsetX = gx;
        targetEyes_.right.pupilOffsetY = gy;
        targetMouth_.pupilOffsetX      = gx / 2;
        targetMouth_.pupilOffsetY      = useExtGaze ? (gy / 3) : 0;
    } else if (emotion_ == EmotionID::SHY) {
        targetEyes_.left.pupilOffsetX  = 0;
        targetEyes_.left.pupilOffsetY  = toFixed(3);
        targetEyes_.right.pupilOffsetX = 0;
        targetEyes_.right.pupilOffsetY = toFixed(3);
        targetMouth_.pupilOffsetX      = 0;
        targetMouth_.pupilOffsetY      = 0;
    } else {
        targetEyes_.left.pupilOffsetX  = 0;
        targetEyes_.left.pupilOffsetY  = 0;
        targetEyes_.right.pupilOffsetX = 0;
        targetEyes_.right.pupilOffsetY = 0;
        targetMouth_.pupilOffsetX      = 0;
        targetMouth_.pupilOffsetY      = 0;
    }
}

void EmotionEngine::springStep(int16_t& pos,
                               int16_t& vel,
                               int16_t target,
                               int16_t stiffNum,
                               int16_t dampNum) {
    int32_t diff = static_cast<int32_t>(target) - static_cast<int32_t>(pos);
    if (diff == 0 && vel == 0) return;

    int32_t accel = (diff * stiffNum) >> 4;
    if (accel == 0 && diff != 0) {
        accel = (diff > 0) ? 1 : -1;
    }

    int32_t sum     = static_cast<int32_t>(vel) + accel;
    int32_t nextVel = (sum * dampNum) >> 4;
    if (nextVel == 0 && diff != 0) {
        nextVel = (diff > 0) ? 1 : -1;
    }
    int32_t nextPos = static_cast<int32_t>(pos) + nextVel;

    if (abs(static_cast<int32_t>(target) - nextPos) <= 1 && abs(nextVel) <= 1) {
        pos = target;
        vel = 0;
    } else {
        pos = static_cast<int16_t>(nextPos);
        vel = static_cast<int16_t>(nextVel);
    }
}

void EmotionEngine::springEye(EyeParams& cur,
                              EyeVelocity& vel,
                              const EyeParams& target) {
    // Juicy spring overshoot on shape & position (~10% bounce)
    springStep(cur.centerX,      vel.centerX,      target.centerX,      5, 10);
    springStep(cur.centerY,      vel.centerY,      target.centerY,      5, 10);
    springStep(cur.width,        vel.width,        target.width,        5, 10);
    springStep(cur.height,       vel.height,       target.height,       5, 10);
    if (target.cornerRadius < 0) {
        cur.cornerRadius = -1;
        vel.cornerRadius = 0;
    } else {
        if (cur.cornerRadius < 0) cur.cornerRadius = target.cornerRadius;
        springStep(cur.cornerRadius, vel.cornerRadius, target.cornerRadius, 5, 10);
    }
    springStep(cur.pupilOffsetX, vel.pupilOffsetX, target.pupilOffsetX, 5, 10);
    springStep(cur.pupilOffsetY, vel.pupilOffsetY, target.pupilOffsetY, 5, 10);

    // Crisp zero-overshoot damping on eyelid masks
    springStep(cur.topEyelidSlope,    vel.topEyelidSlope,    target.topEyelidSlope,    6, 8);
    springStep(cur.topEyelidCover,    vel.topEyelidCover,    target.topEyelidCover,    6, 8);
    springStep(cur.bottomEyelidCover, vel.bottomEyelidCover, target.bottomEyelidCover, 6, 8);
}

void EmotionEngine::springStepAll() {
    // Squash-and-stretch blink: widen slightly while squashing height -> 2px
    EyeParams leftTarget  = targetEyes_.left;
    EyeParams rightTarget = targetEyes_.right;
    EyeParams mouthTarget = targetMouth_;

    if (isWinkClosed()) {
        // Exaggerated cheek-squish wink: right cheek lifts & squishes, left eye tilts & grins, mouth smirks
        rightTarget.centerY           = EYE_BASE_Y - toFixed(6);
        rightTarget.width             = toFixed(34);
        rightTarget.height            = toFixed(14);

        leftTarget.centerY            = EYE_BASE_Y + toFixed(3);
        leftTarget.width              = toFixed(29);
        leftTarget.height             = toFixed(30);
        leftTarget.bottomEyelidCover  = 62;
        leftTarget.pupilOffsetX      += toFixed(5);

        mouthTarget.centerX          += toFixed(6);
        mouthTarget.centerY          -= toFixed(3);
    }

    if (isBlinking_) {
        leftTarget.height   = toFixed(2);
        rightTarget.height  = toFixed(2);
        leftTarget.width   += toFixed(5);
        rightTarget.width  += toFixed(5);
    }

    springEye(currentEyes_.left,  velEyes_.left,  leftTarget);
    springEye(currentEyes_.right, velEyes_.right, rightTarget);
    springEye(currentMouth_,      velMouth_,      mouthTarget);
}

void EmotionEngine::composeRenderEyes(uint32_t nowMs) {
    renderEyes_  = currentEyes_;
    renderMouth_ = currentMouth_;

    int16_t bobY = 0;
    if (emotion_ == EmotionID::IDLE || emotion_ == EmotionID::SLEEPY ||
        emotion_ == EmotionID::HUNGRY) {
        uint16_t p  = (animPhaseMs_ >> 4) & 0x7F;
        int16_t tri = (p < 64) ? static_cast<int16_t>(p) : static_cast<int16_t>(127 - p);
        bobY = static_cast<int16_t>((tri - 32) / 2);

        // Curious head-tilt in IDLE
        if (emotion_ == EmotionID::IDLE && headTiltDir_ != 0) {
            renderEyes_.left.centerY  += toFixed(2 * headTiltDir_);
            renderEyes_.right.centerY -= toFixed(2 * headTiltDir_);
            renderEyes_.left.height   += toFixed(headTiltDir_ > 0 ? -2 : 2);
            renderEyes_.right.height  += toFixed(headTiltDir_ > 0 ? 2 : -2);
        }
    } else if (emotion_ == EmotionID::HAPPY || emotion_ == EmotionID::EATING) {
        uint16_t p  = (animPhaseMs_ >> 2) & 0x3F;
        int16_t tri = (p < 32) ? static_cast<int16_t>(p) : static_cast<int16_t>(63 - p);
        bobY = static_cast<int16_t>(tri - 16);
    } else if (emotion_ == EmotionID::WINK) {
        uint16_t p  = (winkPhaseMs_ >> 4) & 0x3F;
        int16_t tri = (p < 32) ? static_cast<int16_t>(p) : static_cast<int16_t>(63 - p);
        bobY = static_cast<int16_t>((tri - 16) / 2);
    } else if (emotion_ == EmotionID::DIZZY) {
        uint16_t p     = (animPhaseMs_ >> 3) & 0x3F;
        int16_t wobble = (p < 32) ? static_cast<int16_t>(p - 16) : static_cast<int16_t>(48 - p);
        renderEyes_.left.centerY  += wobble;
        renderEyes_.right.centerY -= wobble;
    } else if (emotion_ == EmotionID::CRYING) {
        int16_t tremble = ((animPhaseMs_ >> 6) & 0x01) ? toFixed(1) : -toFixed(1);
        renderEyes_.left.centerX  += tremble;
        renderEyes_.right.centerX += tremble;
        bobY = ((animPhaseMs_ >> 7) & 0x01) ? toFixed(1) : 0;
    }

    if (specialAnim_ == SpecialAnim::WAKE_YAWN) {
        uint16_t el = static_cast<uint16_t>(nowMs - specialStartMs_);
        if (specialStage_ == 1) {
            // Cozy stirring wiggle as lids start opening
            int16_t wig = ((el >> 6) & 0x01) ? toFixed(1) : -toFixed(1);
            renderEyes_.left.centerX  += wig;
            renderEyes_.right.centerX += wig;
            renderEyes_.left.topEyelidCover  = 110;
            renderEyes_.right.topEyelidCover = 110;
        } else if (specialStage_ == 2) {
            // Stretch head upward & scrunch eyes tightly while yawning
            uint16_t yp = (el > 550U) ? (el - 550U) : 0;
            if (yp > 1100U) yp = 1100U;
            int16_t lift = (yp < 550U)
                               ? static_cast<int16_t>((yp * toFixed(5)) / 550U)
                               : static_cast<int16_t>(((1100U - yp) * toFixed(5)) / 550U);
            bobY -= lift;
            renderEyes_.left.height  = toFixed(6);
            renderEyes_.right.height = toFixed(6);
            renderEyes_.left.width   = toFixed(28);
            renderEyes_.right.width  = toFixed(28);
            renderMouth_.centerY    -= lift / 2;
        } else if (specialStage_ == 3) {
            // Groggy half-open wake glance easing lids open smoothly
            uint16_t gp = (el > 1650U) ? (el - 1650U) : 0;
            if (gp > 1350U) gp = 1350U;
            uint8_t lid = static_cast<uint8_t>(95U - (gp * 75U) / 1350U);
            renderEyes_.left.topEyelidCover  = lid;
            renderEyes_.right.topEyelidCover = lid;
        }
    } else if (specialAnim_ == SpecialAnim::KARAOKE) {
        // Rhythmic head-bop bounce & sway to the beat!
        uint16_t bp = (animPhaseMs_ >> 2) & 0x3F;
        int16_t bTri = (bp < 32) ? static_cast<int16_t>(bp) : static_cast<int16_t>(63 - bp);
        bobY = -static_cast<int16_t>((bTri * 5) / 4);
        int16_t sp = ((animPhaseMs_ >> 3) & 0x3F);
        int16_t sTri = (sp < 32) ? static_cast<int16_t>(sp - 16) : static_cast<int16_t>(48 - sp);
        int16_t sway = static_cast<int16_t>(sTri / 3);
        renderEyes_.left.centerX  += sway;
        renderEyes_.right.centerX += sway;
        renderMouth_.centerX      += sway;
        renderMouth_.centerY      += bobY / 2;
    } else if (specialAnim_ == SpecialAnim::BATT_FULL) {
        // Excited rhythmic jump beside full battery icon
        uint16_t p  = (animPhaseMs_ >> 2) & 0x3F;
        int16_t tri = (p < 32) ? static_cast<int16_t>(p) : static_cast<int16_t>(63 - p);
        bobY -= static_cast<int16_t>((tri * 5) / 2);
    }

    if (pomodoroActive_ && specialAnim_ == SpecialAnim::NONE) {
        // Widen both eyes into sleek digital timer lenses (keeping natural blink compression!)
        renderEyes_.left.centerX  = toFixed(34);
        renderEyes_.right.centerX = toFixed(94);
        renderEyes_.left.centerY  = toFixed(27);
        renderEyes_.right.centerY = toFixed(27);
        renderEyes_.left.width    = toFixed(42);
        renderEyes_.right.width   = toFixed(42);
        if (currentEyes_.left.height > toFixed(28)) {
            renderEyes_.left.height  = toFixed(42);
            renderEyes_.right.height = toFixed(42);
        }
        renderEyes_.left.cornerRadius   = toFixed(9);
        renderEyes_.right.cornerRadius  = toFixed(9);
        renderEyes_.left.pupilOffsetX   = 0;
        renderEyes_.right.pupilOffsetX  = 0;
        renderEyes_.left.pupilOffsetY   = 0;
        renderEyes_.right.pupilOffsetY  = 0;
        renderEyes_.left.topEyelidSlope = 0;
        renderEyes_.right.topEyelidSlope = 0;
        renderMouth_.centerY            = toFixed(55);
        bobY = static_cast<int16_t>(bobY / 2);
    }

    renderEyes_.left.centerY  += bobY;
    renderEyes_.right.centerY += bobY;

    (void)nowMs;
}
