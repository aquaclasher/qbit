#include "InputProvider.h"
#include <Arduino.h>
#include <math.h>

#ifdef TARGET_ESP32_C3
#include <Wire.h>
#endif

InputProvider::InputProvider()
    : simUpsideDown_(false),
      touchMode_(TouchActionMode::CYCLE),
      imuMode_(ImuMode::AUTO)
#ifdef TARGET_ESP32_C3
    , lastTouchPressed_(false),
      touchLongHandled_(false),
      petHoldActive_(false),
      touchDownMs_(0),
      lastPetRefreshMs_(0),
      tapSeqCount_(0),
      tapSeqReleaseMs_(0),
      mpuPresent_(false),
      mpuFilterInit_(false),
      biasX_(0.0f),
      biasY_(0.0f),
      biasZ_(0.0f),
      smoothGx_(0.0f),
      smoothGy_(0.0f),
      smoothGz_(1.0f),
      wasTilted_(false),
      isUpsideDown_(false),
      effectiveDeskMode_(true),
      stillSinceMs_(0),
      movingSinceMs_(0),
      upsideDownSinceMs_(0),
      lastMpuPollMs_(0),
      lastImuTapMs_(0),
      shakeCooldownUntilMs_(0),
      shakeWindowStartMs_(0),
      lastShakeHitMs_(0),
      shakeHits_(0),
      mpuFailCount_(0),
      nextMpuRetryMs_(0)
#endif
{
}

void InputProvider::begin() {
#ifdef TARGET_ESP32_C3
    pinMode(PIN_TOUCH, TOUCH_ACTIVE_HIGH ? INPUT : INPUT_PULLUP);
    initMPU6050();
#endif
    printHelp();
}

void InputProvider::resetTouchState(bool currentlyPressed) {
#ifdef TARGET_ESP32_C3
    uint32_t now      = millis();
    lastTouchPressed_ = currentlyPressed;
    touchLongHandled_ = currentlyPressed;
    petHoldActive_    = false;
    tapSeqCount_      = 0;
    touchDownMs_      = now;
    tapSeqReleaseMs_  = now;
#else
    (void)currentlyPressed;
#endif
}

void InputProvider::setImuMode(ImuMode mode) {
    imuMode_ = mode;
#ifdef TARGET_ESP32_C3
    if (mode == ImuMode::DESK) {
        effectiveDeskMode_ = true;
    } else if (mode == ImuMode::TRAVEL) {
        effectiveDeskMode_ = false;
    }
    stillSinceMs_  = 0;
    movingSinceMs_ = 0;
#endif
}

bool InputProvider::isDeskModeActive() const {
#ifdef TARGET_ESP32_C3
    if (imuMode_ == ImuMode::DESK) return true;
    if (imuMode_ == ImuMode::TRAVEL) return false;
    return effectiveDeskMode_;
#else
    return false;
#endif
}

void InputProvider::setMpuBias(float bx, float by, float bz) {
#ifdef TARGET_ESP32_C3
    biasX_         = bx;
    biasY_         = by;
    biasZ_         = bz;
    mpuFilterInit_ = false;
#else
    (void)bx; (void)by; (void)bz;
#endif
}

bool InputProvider::calibrateMPU(float& outBx, float& outBy, float& outBz) {
#ifdef TARGET_ESP32_C3
    // Retry connection up to ~1s in case breadboard wire was just reseated
    for (uint8_t tries = 0; tries < 8 && !mpuPresent_; ++tries) {
        initMPU6050();
        if (!mpuPresent_) delay(120);
    }
    if (!mpuPresent_) return false;

    float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
    uint8_t count = 0;
    for (uint8_t i = 0; i < 40; ++i) {
        float gx, gy, gz;
        if (readRawAccel(gx, gy, gz)) {
            sumX += gx;
            sumY += gy;
            sumZ += gz;
            ++count;
        }
        delay(4);
    }
    if (count < 10) return false;

    outBx = sumX / static_cast<float>(count);
    outBy = sumY / static_cast<float>(count);
    outBz = (sumZ / static_cast<float>(count)) - 1.0f; // Assumes upright (+1g Z)
    setMpuBias(outBx, outBy, outBz);
    mpuFailCount_ = 0;
    return true;
#else
    (void)outBx; (void)outBy; (void)outBz;
    return false;
#endif
}

void InputProvider::update(EmotionEngine& engine,
                           MiniGames& games,
                           bool menuOpen,
                           bool clockActive,
                           const TouchCallbacks& cb,
                           uint32_t nowMs) {
    pollSerial(engine, games, cb, nowMs);

#ifdef TARGET_ESP32_C3
    pollTouch(engine, games, menuOpen, clockActive, cb, nowMs);
    if (!menuOpen && !clockActive) {
        if (games.getMode() == AppMode::FACE) {
            pollMPU6050(engine, nowMs);
        } else if (games.needsTilt()) {
            pollTiltForGame(games, nowMs);
        }
    }
#else
    (void)menuOpen;
    (void)clockActive;
#endif
}

void InputProvider::pollSerial(EmotionEngine& engine,
                               MiniGames& games,
                               const TouchCallbacks& cb,
                               uint32_t nowMs) {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r' || c == '\n' || c == ' ') continue;
        engine.notifyInteraction();

        switch (c) {
            case '1':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::IDLE);
                Serial.println(F("-> IDLE"));
                break;
            case '2':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::HAPPY);
                Serial.println(F("-> HAPPY"));
                break;
            case '3':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::ANGRY);
                Serial.println(F("-> ANGRY"));
                break;
            case '4':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::SUS);
                Serial.println(F("-> SUS"));
                break;
            case '5':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::LOVE);
                Serial.println(F("-> LOVE"));
                break;
            case '6':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::SURPRISED);
                Serial.println(F("-> SURPRISED"));
                break;
            case '7':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::DIZZY);
                Serial.println(F("-> DIZZY"));
                break;
            case '8':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::SLEEPY);
                Serial.println(F("-> SLEEPY"));
                break;
            case '9':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::CRYING);
                Serial.println(F("-> CRYING"));
                break;
            case '0':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::WINK);
                Serial.println(F("-> WINK"));
                break;
            case 's':
            case 'S':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::SHY);
                Serial.println(F("-> SHY"));
                break;
            case 'n':
            case 'N':
                engine.setAutoDemo(false);
                engine.setEmotion(EmotionID::HUNGRY);
                engine.showBannerText("FEED ME?", 2500);
                Serial.println(F("-> HUNGRY"));
                break;
            case 'f':
            case 'F':
                engine.triggerFeed();
                Serial.println(F("-> FEED (EATING -> LOVE)"));
                break;
            case 'g':
            case 'G':
                if (cb.onOpenGames) {
                    cb.onOpenGames(nowMs);
                } else {
                    games.cycleGame(nowMs);
                }
                Serial.println(F("-> GAME MENU"));
                break;
            case 'w':
            case 'W':
                if (cb.onToggleWifi) cb.onToggleWifi();
                break;
            case 'm':
            case 'M':
                if (cb.onOpenMenu) cb.onOpenMenu(nowMs);
                break;
            case 'b':
            case 'B':
                engine.triggerBlink();
                Serial.println(F("-> BLINK"));
                break;
            case 'a':
            case 'A':
                engine.setAutoDemo(!engine.isAutoDemo());
                Serial.print(F("-> AUTO DEMO: "));
                Serial.println(engine.isAutoDemo() ? F("ON") : F("OFF"));
                break;
            case 't':
            case 'T':
                engine.showBannerText("HI MOCHI!", 2000);
                Serial.println(F("-> BANNER"));
                break;
            case 'i':
            case 'I':
                engine.setGaze(0.0f, -1.0f);
                Serial.println(F("-> IMU TILT UP"));
                break;
            case 'k':
            case 'K':
                engine.setGaze(0.0f, 1.0f);
                Serial.println(F("-> IMU TILT DOWN"));
                break;
            case 'j':
            case 'J':
                engine.setGaze(-1.0f, 0.0f);
                Serial.println(F("-> IMU TILT LEFT"));
                break;
            case 'l':
            case 'L':
                engine.setGaze(1.0f, 0.0f);
                Serial.println(F("-> IMU TILT RIGHT"));
                break;
            case 'c':
            case 'C':
                engine.clearGaze();
                Serial.println(F("-> IMU CENTER"));
                break;
            case 'p':
            case 'P':
                engine.triggerTap();
                Serial.println(F("-> IMU TAP"));
                break;
            case 'x':
            case 'X':
                engine.triggerShake();
                Serial.println(F("-> IMU SHAKE (JOLT -> DIZZY)"));
                break;
            case 'u':
            case 'U':
                simUpsideDown_ = !simUpsideDown_;
                if (simUpsideDown_) {
                    engine.setAutoDemo(false);
                    engine.setEmotion(EmotionID::SLEEPY);
                    Serial.println(F("-> IMU UPSIDE-DOWN (SLEEPY)"));
                } else {
                    engine.triggerReaction(EmotionID::SURPRISED, 1000);
                    Serial.println(F("-> IMU UPRIGHT (WAKE)"));
                }
                break;
            case 'h':
            case 'H':
            case '?':
                printHelp();
                break;
            default:
                break;
        }
    }
}

void InputProvider::printHelp() const {
    Serial.println(F("=== Companion Bot Controls ==="));
    Serial.println(F("1:IDLE 2:HAPPY 3:ANGRY 4:SUS"));
    Serial.println(F("5:LOVE 6:SURPRISED 7:DIZZY 8:SLEEPY"));
    Serial.println(F("9:CRYING 0:WINK s:SHY n:Hungry f:Feed"));
    Serial.println(F("g:Game m:Menu w:WiFi b:Blink a:Demo t:Talk"));
    Serial.println(F("IMU -> i/j/k/l:Tilt c:Center p:Tap x:Shake u:Flip"));
}

#ifdef TARGET_ESP32_C3
void InputProvider::initMPU6050() {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x6B);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        Serial.println(F("MPU6050 not detected at 0x68 (continuing without IMU)"));
        mpuPresent_ = false;
        return;
    }

    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1C);
    Wire.write(0x08); // +/-4g (8192 LSB/g)
    Wire.endTransmission();

    mpuPresent_ = true;
    Serial.println(F("MPU6050 initialized (+/-4g @ 400kHz)"));
}

bool InputProvider::readRawAccel(float& gx, float& gy, float& gz) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x3B);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    if (Wire.requestFrom(static_cast<int>(MPU6050_ADDR), 6, true) != 6) {
        return false;
    }

    int16_t rawX = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
    int16_t rawY = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
    int16_t rawZ = static_cast<int16_t>((Wire.read() << 8) | Wire.read());

    gx = static_cast<float>(rawX) / 8192.0f;
    gy = static_cast<float>(rawY) / 8192.0f;
    gz = static_cast<float>(rawZ) / 8192.0f;
    return true;
}

void InputProvider::pollTouch(EmotionEngine& engine,
                              MiniGames& games,
                              bool menuOpen,
                              bool clockActive,
                              const TouchCallbacks& cb,
                              uint32_t nowMs) {
    bool raw     = (digitalRead(PIN_TOUCH) == HIGH);
    bool pressed = TOUCH_ACTIVE_HIGH ? raw : !raw;

    // 0. Inside Clock & Weather view: any tap exits back to Face
    if (clockActive) {
        if (!lastTouchPressed_ && pressed) {
            touchLongHandled_ = true;
            if (cb.onExitClock) cb.onExitClock();
        }
        tapSeqCount_      = 0;
        petHoldActive_    = false;
        lastTouchPressed_ = pressed;
        return;
    }

    // 1. Inside On-Device OLED Menu: 1x tap = down, 2x tap = up (both circular), 500ms hold = select
    if (menuOpen) {
        if (!lastTouchPressed_ && pressed) {
            touchDownMs_      = nowMs;
            touchLongHandled_ = false;
        } else if (pressed && !touchLongHandled_ && (nowMs - touchDownMs_ >= 500)) {
            touchLongHandled_ = true;
            tapSeqCount_      = 0;
            if (cb.onMenuSelect) cb.onMenuSelect(nowMs);
        } else if (lastTouchPressed_ && !pressed && !touchLongHandled_) {
            if (nowMs - touchDownMs_ >= 35) {
                ++tapSeqCount_;
                tapSeqReleaseMs_ = nowMs;
                if (tapSeqCount_ >= 2) {
                    tapSeqCount_ = 0;
                    if (cb.onMenuPrev) cb.onMenuPrev(nowMs);
                }
            }
        }

        if (!pressed && tapSeqCount_ == 1 && (nowMs - tapSeqReleaseMs_ >= 260)) {
            tapSeqCount_ = 0;
            if (cb.onMenuNext) cb.onMenuNext(nowMs);
        }

        petHoldActive_    = false;
        lastTouchPressed_ = pressed;
        return;
    }

    // 2. Inside Mini-Games / Bitmap Viewer: zero-latency tap, 800ms hold = exit
    if (games.getMode() != AppMode::FACE) {
        if (!lastTouchPressed_ && pressed) {
            touchDownMs_      = nowMs;
            touchLongHandled_ = false;
            games.onTap(nowMs);
        } else if (pressed && !touchLongHandled_ && (nowMs - touchDownMs_ >= 800)) {
            touchLongHandled_ = true;
            games.exitToFace();
            engine.showBannerText("BACK!", 1200);
        }
        tapSeqCount_      = 0;
        petHoldActive_    = false;
        lastTouchPressed_ = pressed;
        return;
    }

    // 3. On FACE screen: Hold(450ms)=Pet, Tap->Hold(550ms)=Menu, 1x=Context, 2x=Next, 3x=Wi-Fi, 4x=Games
    if (!lastTouchPressed_ && pressed) {
        touchDownMs_      = nowMs;
        touchLongHandled_ = false;
        petHoldActive_    = false;
        engine.notifyInteraction();
    } else if (pressed) {
        if (tapSeqCount_ == 0) {
            if (!touchLongHandled_ && !petHoldActive_ && (nowMs - touchDownMs_ >= 450)) {
                touchLongHandled_ = true;
                if (engine.getEmotion() == EmotionID::SLEEPY) {
                    petHoldActive_ = false;
                    engine.triggerGentleWake();
                } else {
                    petHoldActive_    = true;
                    lastPetRefreshMs_ = nowMs;
                    engine.triggerReaction(EmotionID::LOVE, 2200);
                    engine.showBannerText("PURR~", 1600);
                }
            } else if (petHoldActive_ && (nowMs - lastPetRefreshMs_ >= 1100)) {
                lastPetRefreshMs_ = nowMs;
                engine.triggerReaction(EmotionID::LOVE, 1800);
            }
        } else if (!touchLongHandled_ && (nowMs - touchDownMs_ >= 550)) {
            touchLongHandled_ = true;
            uint8_t prevTaps  = tapSeqCount_;
            tapSeqCount_      = 0;
            if (prevTaps == 1 && cb.onOpenMenu) {
                cb.onOpenMenu(nowMs);
            }
        }
    } else if (lastTouchPressed_ && !pressed) {
        petHoldActive_ = false;
        if (!touchLongHandled_ && (nowMs - touchDownMs_ >= 35)) {
            if (tapSeqCount_ < 10) ++tapSeqCount_;
            tapSeqReleaseMs_ = nowMs;
        }
    }

    if (!pressed && tapSeqCount_ > 0 && (nowMs - tapSeqReleaseMs_ >= 400)) {
        uint8_t taps = tapSeqCount_;
        tapSeqCount_ = 0;

        if (taps >= 4) {
            // 4-tap shortcut: open dedicated Game Menu!
            if (cb.onOpenGames) cb.onOpenGames(nowMs);
            else games.cycleGame(nowMs);
        } else if (taps == 3) {
            // Triple-tap shortcut: instant Wi-Fi ON/OFF toggle!
            if (cb.onToggleWifi) cb.onToggleWifi();
        } else if (taps == 2) {
            // Double-tap: quick-cycle mood
            engine.setAutoDemo(false);
            engine.nextEmotion();
        } else {
            // Single-tap: contextual feed/hydrate/wake/karaoke or configured touchMode_
            if (engine.isHungry()) {
                engine.triggerFeed();
            } else if (engine.isThirsty()) {
                engine.triggerDrink();
            } else if (engine.isKaraoke()) {
                engine.triggerKaraoke(false);
            } else if (engine.getEmotion() == EmotionID::SLEEPY) {
                engine.triggerGentleWake();
            } else if (touchMode_ == TouchActionMode::CYCLE) {
                engine.setAutoDemo(false);
                engine.nextEmotion();
            } else if (touchMode_ == TouchActionMode::PET) {
                engine.triggerReaction(EmotionID::LOVE, 2500);
                engine.showBannerText("LOVE U!", 1400);
            } else {
                engine.triggerTap();
            }
        }
    }

    lastTouchPressed_ = pressed;
}

bool InputProvider::ensureMpuReady(uint32_t nowMs) {
    if (mpuPresent_) return true;
    if (static_cast<int32_t>(nowMs - nextMpuRetryMs_) < 0) {
        return false;
    }
    nextMpuRetryMs_ = nowMs + 3000UL;
    initMPU6050();
    if (mpuPresent_) {
        mpuFailCount_  = 0;
        mpuFilterInit_ = false;
    }
    return mpuPresent_;
}

void InputProvider::pollTiltForGame(MiniGames& games, uint32_t nowMs) {
    if (games.isExternalTiltActive(nowMs)) {
        return;
    }
    if (!ensureMpuReady(nowMs) || (nowMs - lastMpuPollMs_ < 25)) {
        return;
    }
    lastMpuPollMs_ = nowMs;

    float rawGx, rawGy, rawGz;
    if (!readRawAccel(rawGx, rawGy, rawGz)) {
        if (++mpuFailCount_ >= 5) {
            mpuPresent_     = false;
            mpuFilterInit_  = false;
            nextMpuRetryMs_ = nowMs + 3000UL;
        }
        return;
    }
    mpuFailCount_ = 0;

    float gx = rawGx - biasX_;
    float gy = rawGy - biasY_;
    float gz = rawGz - biasZ_;

    if (!mpuFilterInit_) {
        smoothGx_      = gx;
        smoothGy_      = gy;
        smoothGz_      = gz;
        mpuFilterInit_ = true;
        return;
    }

    constexpr float ALPHA = 0.25f;
    smoothGx_ += (gx - smoothGx_) * ALPHA;
    smoothGy_ += (gy - smoothGy_) * ALPHA;
    smoothGz_ += (gz - smoothGz_) * ALPHA;

    constexpr float FULL_G = 0.50f;
    float tx = smoothGx_ / FULL_G;
    float ty = smoothGy_ / FULL_G;
    games.setTilt(tx, ty);
}

void InputProvider::pollMPU6050(EmotionEngine& engine, uint32_t nowMs) {
    if (!ensureMpuReady(nowMs) || (nowMs - lastMpuPollMs_ < 25)) {
        return;
    }
    lastMpuPollMs_ = nowMs;

    float rawGx, rawGy, rawGz;
    if (!readRawAccel(rawGx, rawGy, rawGz)) {
        if (++mpuFailCount_ >= 5) {
            mpuPresent_     = false;
            mpuFilterInit_  = false;
            nextMpuRetryMs_ = nowMs + 3000UL;
            Serial.println(F("MPU6050 disconnected (auto-retrying every 3s)"));
        }
        return;
    }
    mpuFailCount_ = 0;

    float gx = rawGx - biasX_;
    float gy = rawGy - biasY_;
    float gz = rawGz - biasZ_;

    if (!mpuFilterInit_) {
        smoothGx_      = gx;
        smoothGy_      = gy;
        smoothGz_      = gz;
        mpuFilterInit_ = true;
        return;
    }

    float dgx   = gx - smoothGx_;
    float dgy   = gy - smoothGy_;
    float dgz   = gz - smoothGz_;
    float delta = fabsf(dgx) + fabsf(dgy) + fabsf(dgz);

    constexpr float ALPHA = 0.20f;
    smoothGx_ += dgx * ALPHA;
    smoothGy_ += dgy * ALPHA;
    smoothGz_ += dgz * ALPHA;

    // 0. Smart Auto Desk/Travel switching
    if (imuMode_ == ImuMode::AUTO) {
        if (delta < 0.08f && smoothGz_ > 0.70f) {
            movingSinceMs_ = 0;
            if (stillSinceMs_ == 0) {
                stillSinceMs_ = nowMs;
            } else if (!effectiveDeskMode_ && (nowMs - stillSinceMs_ >= 3000UL)) {
                effectiveDeskMode_ = true;
            }
        } else if (delta > 0.35f) {
            stillSinceMs_ = 0;
            if (movingSinceMs_ == 0) {
                movingSinceMs_ = nowMs;
            } else if (effectiveDeskMode_ && (nowMs - movingSinceMs_ >= 1500UL)) {
                effectiveDeskMode_ = false;
            }
        }
    }

    // 1. Upside-down -> SLEEPY (sustained 350ms)
    if (smoothGz_ < -0.65f) {
        if (upsideDownSinceMs_ == 0) {
            upsideDownSinceMs_ = nowMs;
        } else if (!isUpsideDown_ && (nowMs - upsideDownSinceMs_ >= 350)) {
            isUpsideDown_ = true;
            engine.setAutoDemo(false);
            engine.setEmotion(EmotionID::SLEEPY);
        }
    } else {
        upsideDownSinceMs_ = 0;
        if (isUpsideDown_ && smoothGz_ > -0.30f) {
            isUpsideDown_ = false;
            engine.triggerReaction(EmotionID::SURPRISED, 1000);
        }
    }

    // 2. Shake vs. Directional Boop (requires >=3 spaced spikes so 1 tap never triggers shake!)
    bool deskActive = isDeskModeActive();
    float shakeThresh = deskActive ? 1.45f : 2.20f;

    if (static_cast<int32_t>(nowMs - shakeCooldownUntilMs_) >= 0) {
        if (delta > shakeThresh) {
            if (nowMs - shakeWindowStartMs_ > 650UL) {
                shakeWindowStartMs_ = nowMs;
                lastShakeHitMs_     = nowMs;
                shakeHits_          = 1;
            } else if (nowMs - lastShakeHitMs_ >= 80UL) {
                lastShakeHitMs_ = nowMs;
                ++shakeHits_;
            }

            if (shakeHits_ >= 3) {
                shakeHits_            = 0;
                shakeCooldownUntilMs_ = nowMs + 3500UL;
                engine.triggerShake();
                return;
            }
        } else if (deskActive && delta > 0.65f && (nowMs - lastImuTapMs_ > 280UL)) {
            lastImuTapMs_ = nowMs;
            int8_t dirX = (dgx >= 0.0f) ? 1 : -1;
            int8_t dirY = (dgy >= 0.0f) ? 1 : -1;
            engine.triggerDirectionalTap(dirX, dirY);
        }
    }

    // 3. Tilt -> Gaze (with deadzone so flat desk keeps normal saccades)
    if (!isUpsideDown_) {
        constexpr float DEADZONE = 0.12f;
        constexpr float FULL_G   = 0.65f;

        auto mapAxis = [](float v) -> float {
            float av = fabsf(v);
            if (av <= DEADZONE) return 0.0f;
            float norm = (av - DEADZONE) / (FULL_G - DEADZONE);
            if (norm > 1.0f) norm = 1.0f;
            return (v < 0.0f) ? -norm : norm;
        };

        float tx = mapAxis(smoothGx_);
        float ty = mapAxis(smoothGy_);

        if (tx != 0.0f || ty != 0.0f) {
            engine.setGaze(tx, ty);
            wasTilted_ = true;
        } else if (wasTilted_) {
            engine.clearGaze();
            wasTilted_ = false;
        }
    }
}
#endif
