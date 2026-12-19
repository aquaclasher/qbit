#pragma once
#include <stdint.h>
#include "Config.h"
#include "Types.h"

class EmotionEngine {
public:
    EmotionEngine();

    void begin(uint32_t nowMs);
    void update(uint32_t nowMs);

    // Control hooks
    void setEmotion(EmotionID id);
    void nextEmotion();
    void triggerReaction(EmotionID id, uint16_t durationMs);
    void triggerTap();
    void triggerDirectionalTap(int8_t dirX, int8_t dirY);
    void triggerShake();
    void triggerFeed();
    void triggerWaterReminder();
    void triggerDrink();
    void triggerGentleWake();
    void triggerKaraoke(bool on, const char* title = nullptr);
    void triggerBatteryAnim(BatteryState state);
    void notifyInteraction();
    void setGaze(float x, float y);
    void clearGaze();
    void triggerBlink();
    void showBannerText(const char* msg, uint16_t durationMs = 2000, bool dockRight = false);
    void setAutoDemo(bool enabled);
    void setLivingMode(bool enabled);
    void setDemoIntervalMs(uint16_t ms);
    void setHungryIntervalMin(uint16_t minutes);
    void setWaterIntervalMin(uint16_t minutes);
    void playMacro(uint8_t macroId);
    void startPomodoro(uint16_t focusMinutes);
    void stopPomodoro();

    bool isAutoDemo() const { return autoDemo_; }
    bool isLivingMode() const { return livingMode_; }
    bool isHungry() const { return emotion_ == EmotionID::HUNGRY; }
    bool isThirsty() const { return specialAnim_ == SpecialAnim::WATER_REMIND; }
    bool isKaraoke() const { return specialAnim_ == SpecialAnim::KARAOKE; }
    bool isWinkClosed() const;
    uint16_t getDemoIntervalMs() const { return demoIntervalMs_; }
    bool isPomodoroActive() const { return pomodoroActive_; }
    bool isPomodoroBreak() const { return pomodoroIsBreak_; }
    uint32_t getPomodoroRemainingSec() const;
    RenderExtras getRenderExtras() const;
    EmotionID getEmotion() const { return emotion_; }
    const EyePair& getRenderEyes() const { return renderEyes_; }
    const EyeParams& getRenderMouth() const { return renderMouth_; }
    uint16_t getAnimPhaseMs() const { return animPhaseMs_; }
    const char* getBannerText() const;
    uint16_t getBannerElapsedMs() const;
    uint16_t getBannerRemainingMs() const;
    bool isBannerOnRight() const { return bannerDockRight_; }
    uint16_t getHungryIntervalMin() const { return hungryMinutes_; }
    uint16_t getWaterIntervalMin() const { return waterMinutes_; }

private:
    EyePair    currentEyes_;
    EyePair    targetEyes_;
    EyePair    renderEyes_;
    EyePairVel velEyes_;

    EyeParams   currentMouth_;
    EyeParams   targetMouth_;
    EyeParams   renderMouth_;
    EyeVelocity velMouth_;

    EmotionID emotion_;
    bool      autoDemo_;
    bool      livingMode_;

    // Smooth blink-through state
    bool      isBlinking_;
    bool      doubleBlinkPending_;
    uint32_t  blinkStartMs_;
    uint32_t  nextBlinkMs_;
    bool      pendingEmotionSwitch_;
    EmotionID queuedEmotion_;
    uint32_t  switchApplyMs_;

    // Saccade & external gaze
    int16_t  saccadeX_;
    int16_t  saccadeY_;
    int16_t  extGazeX_;
    int16_t  extGazeY_;
    uint32_t nextSaccadeMs_;
    uint32_t extGazeUntilMs_;

    // Demo, living personality & animation timers
    uint32_t lastUpdateMs_;
    uint32_t lastDemoSwitchMs_;
    uint16_t animPhaseMs_;
    uint16_t winkPhaseMs_;
    uint16_t demoIntervalMs_;
    uint16_t hungryMinutes_;
    uint16_t waterMinutes_;
    uint32_t lastInteractionMs_;
    uint32_t lastFedMs_;
    uint32_t lastWaterMs_;
    uint32_t nextLivingBeatMs_;
    uint32_t headTiltUntilMs_;
    int8_t   headTiltDir_;

    // Timed reaction override (e.g. tap -> SURPRISED, shake -> DIZZY)
    bool      reactionActive_;
    EmotionID reactionReturnEmotion_;
    uint32_t  reactionUntilMs_;

    // Multi-tap annoyance escalation & shake sequence
    uint8_t   tapCount_;
    uint32_t  lastTapMs_;
    bool      shakePendingDizzy_;
    bool      angryAfterDizzy_;
    uint32_t  shakeUntilMs_;

    // Hungry -> Eating -> Love feeding sequence
    uint8_t   feedStage_;       // 0=none, 1..4
    uint32_t  feedStageUntilMs_;

    // Special procedural overlays (hydration, yawn wake, battery buddy)
    SpecialAnim specialAnim_;
    uint8_t     specialStage_;
    uint32_t    specialStartMs_;
    uint32_t    specialUntilMs_;
    uint32_t    waterNudgeMs_;

    // Non-blocking emote macro sequencer
    bool      macroActive_;
    uint8_t   macroId_;
    uint8_t   macroStep_;
    uint32_t  macroNextStepMs_;

    // Pomodoro desk-buddy timer
    bool      pomodoroActive_;
    bool      pomodoroIsBreak_;
    bool      pomodoroHalfNotified_;
    bool      pomodoroOneMinNotified_;
    uint32_t  pomodoroTotalSec_;
    uint32_t  pomodoroEndMs_;

    // Static banner buffer (zero heap)
    char     bannerBuf_[BANNER_BUF_SIZE];
    uint32_t bannerShownAtMs_;
    uint32_t bannerUntilMs_;
    bool     bannerDockRight_;

    void applyEmotionDirect(EmotionID id);
    void advanceMacro(uint32_t nowMs);
    void updateLivingBehavior(uint32_t nowMs);
    void loadPreset(EmotionID id, EyePair& outEyes, EyeParams& outMouth) const;
    void updateBlink(uint32_t nowMs);
    void updateSaccade(uint32_t nowMs);
    void springStepAll();
    void composeRenderEyes(uint32_t nowMs);

    static void springStep(int16_t& pos,
                           int16_t& vel,
                           int16_t target,
                           int16_t stiffNum,
                           int16_t dampNum);
    static void springEye(EyeParams& cur,
                          EyeVelocity& vel,
                          const EyeParams& target);
};
