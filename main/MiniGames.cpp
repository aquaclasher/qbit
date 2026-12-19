#include "MiniGames.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#ifdef TARGET_ESP32_C3
#include <Preferences.h>
#endif

namespace {
constexpr int16_t GROUND_Y   = 54;
constexpr int16_t PLAYER_X   = 18;
constexpr int16_t PLAYER_SZ  = 12;
constexpr int16_t REST_Y_FP  = toFixed(GROUND_Y - PLAYER_SZ);

constexpr int16_t STACK_MIN_X = 14;
constexpr int16_t STACK_MAX_X = 114;
constexpr uint8_t STACK_H     = 7;

constexpr uint8_t PADDLE_W   = 26;
constexpr int16_t PADDLE_Y   = 58;
} // namespace

MiniGames::MiniGames()
    : mode_(AppMode::FACE),
      streamHead_(0),
      streamTail_(0),
      streamCount_(0),
      streamFps_(12),
      nextStreamPopMs_(0),
      streamBuffering_(false),
      streamSeqInit_(false),
      lastStreamSeq_(0),
      streamRxCount_(0),
      streamLostCount_(0),
      hasBitmap_(false),
      streamActive_(false),
      lastStreamMs_(0),
      extTiltUntilMs_(0),
      tiltX_(0.0f),
      tiltY_(0.0f),
      playerY_(REST_Y_FP),
      playerVy_(0),
      obsX_(SCREEN_WIDTH),
      obsW_(8),
      obsH_(12),
      obsSpeed_(3),
      jumpScore_(0),
      bestJumpScore_(0),
      jumpGameOver_(false),
      reflexState_(ReflexState::WAIT),
      reflexTriggerMs_(0),
      lastReflexMs_(0),
      bestReflexMs_(0),
      reflexTooEarly_(false),
      flappyY_(toFixed(28)),
      flappyVy_(0),
      flappyScore_(0),
      bestFlappyScore_(0),
      flappyGameOver_(false),
      stackVisCount_(0),
      curBlockX_(42),
      curBlockW_(44),
      curBlockDir_(1),
      curBlockSpeed_(2),
      stackScore_(0),
      bestStackScore_(0),
      stackGameOver_(false),
      paddleX_(51),
      ballX_(toFixed(64)),
      ballY_(toFixed(54)),
      ballVx_(toFixed(2)),
      ballVy_(-toFixed(2)),
      brickMask_(0x00FFFFFFUL),
      breakoutLives_(3),
      breakoutLevel_(1),
      breakoutLaunched_(false),
      breakoutGameOver_(false),
      breakoutScore_(0),
      bestBreakoutScore_(0),
      shipY_(34),
      spaceSpawnTick_(0),
      boomX_(0),
      boomY_(0),
      boomFrames_(0),
      spaceScore_(0),
      bestSpaceScore_(0),
      spaceGameOver_(false),
      scoresDirty_(false) {
    memset(customBitmap_, 0, sizeof(customBitmap_));
    memset(streamRing_, 0, sizeof(streamRing_));
    memset(pipeX_, 0, sizeof(pipeX_));
    memset(pipeGapY_, 0, sizeof(pipeGapY_));
    memset(pipeScored_, 0, sizeof(pipeScored_));
    memset(stackX_, 0, sizeof(stackX_));
    memset(stackW_, 0, sizeof(stackW_));
    memset(bulletActive_, 0, sizeof(bulletActive_));
    memset(bulletX_, 0, sizeof(bulletX_));
    memset(bulletY_, 0, sizeof(bulletY_));
    memset(enemyActive_, 0, sizeof(enemyActive_));
    memset(enemyX_, 0, sizeof(enemyX_));
    memset(enemyY_, 0, sizeof(enemyY_));
    memset(enemyType_, 0, sizeof(enemyType_));
}

void MiniGames::begin() {
#ifdef TARGET_ESP32_C3
    Preferences p;
    if (p.begin("mochigame", true)) {
        bestJumpScore_     = p.getUShort("hsJmp", 0);
        bestReflexMs_      = p.getUShort("hsRfx", 0);
        bestFlappyScore_   = p.getUShort("hsFlp", 0);
        bestStackScore_    = p.getUShort("hsStk", 0);
        bestBreakoutScore_ = p.getUShort("hsBrk", 0);
        bestSpaceScore_    = p.getUShort("hsSpc", 0);
        p.end();
    }
#endif
}

void MiniGames::saveHighScores() {
    if (!scoresDirty_) return;
#ifdef TARGET_ESP32_C3
    Preferences p;
    if (p.begin("mochigame", false)) {
        p.putUShort("hsJmp", bestJumpScore_);
        p.putUShort("hsRfx", bestReflexMs_);
        p.putUShort("hsFlp", bestFlappyScore_);
        p.putUShort("hsStk", bestStackScore_);
        p.putUShort("hsBrk", bestBreakoutScore_);
        p.putUShort("hsSpc", bestSpaceScore_);
        p.end();
    }
#endif
    scoresDirty_ = false;
}

void MiniGames::exitToFace() {
    saveHighScores();
    mode_            = AppMode::FACE;
    streamActive_    = false;
    streamBuffering_ = false;
    streamSeqInit_   = false;
    streamCount_     = 0;
    streamHead_      = 0;
    streamTail_      = 0;
    extTiltUntilMs_  = 0;
}

void MiniGames::startJumpGame(uint32_t nowMs) {
    (void)nowMs;
    mode_ = AppMode::GAME_JUMP;
    resetJumpRound();
}

void MiniGames::startReflexGame(uint32_t nowMs) {
    mode_ = AppMode::GAME_REFLEX;
    resetReflexRound(nowMs);
}

void MiniGames::startFlappyGame(uint32_t nowMs) {
    (void)nowMs;
    mode_ = AppMode::GAME_FLAPPY;
    resetFlappyRound();
}

void MiniGames::startStackerGame(uint32_t nowMs) {
    (void)nowMs;
    mode_ = AppMode::GAME_STACKER;
    resetStackerRound();
}

void MiniGames::startBreakoutGame(uint32_t nowMs) {
    (void)nowMs;
    mode_ = AppMode::GAME_BREAKOUT;
    resetBreakoutRound(true);
}

void MiniGames::startSpaceGame(uint32_t nowMs) {
    (void)nowMs;
    mode_ = AppMode::GAME_SPACE;
    resetSpaceRound();
}

void MiniGames::cycleGame(uint32_t nowMs) {
    if (mode_ == AppMode::FACE || mode_ == AppMode::BITMAP) {
        startJumpGame(nowMs);
    } else if (mode_ == AppMode::GAME_JUMP) {
        startReflexGame(nowMs);
    } else if (mode_ == AppMode::GAME_REFLEX) {
        startFlappyGame(nowMs);
    } else if (mode_ == AppMode::GAME_FLAPPY) {
        startStackerGame(nowMs);
    } else if (mode_ == AppMode::GAME_STACKER) {
        startBreakoutGame(nowMs);
    } else if (mode_ == AppMode::GAME_BREAKOUT) {
        startSpaceGame(nowMs);
    } else {
        exitToFace();
    }
}

void MiniGames::setCustomBitmap(const uint8_t* data1024) {
    if (data1024 == nullptr) return;
    memcpy(customBitmap_, data1024, sizeof(customBitmap_));
    hasBitmap_       = true;
    streamActive_    = false;
    streamBuffering_ = false;
    streamSeqInit_   = false;
    streamCount_     = 0;
    streamHead_      = 0;
    streamTail_      = 0;
    mode_            = AppMode::BITMAP;
}

void MiniGames::setStreamFrame(const uint8_t* data1024, uint32_t nowMs) {
    if (data1024 == nullptr) return;
    memcpy(customBitmap_, data1024, sizeof(customBitmap_));
    if (!streamActive_) {
        streamRxCount_   = 0;
        streamLostCount_ = 0;
    }
    ++streamRxCount_;
    hasBitmap_       = true;
    streamActive_    = true;
    streamBuffering_ = false;
    streamSeqInit_   = false;
    streamCount_     = 0;
    streamHead_      = 0;
    streamTail_      = 0;
    lastStreamMs_    = nowMs;
    mode_            = AppMode::BITMAP;
}

void MiniGames::pushStreamFrame(const uint8_t* data1024, uint8_t fps, uint8_t seq, uint32_t nowMs) {
    if (data1024 == nullptr) return;
    if (fps < 4) fps = 4;
    if (fps > 30) fps = 30;
    streamFps_ = fps;

    if (!streamActive_) {
        memcpy(customBitmap_, data1024, sizeof(customBitmap_));
        hasBitmap_       = true;
        streamActive_    = true;
        streamBuffering_ = true;
        streamSeqInit_   = true;
        lastStreamSeq_   = seq;
        streamRxCount_   = 1;
        streamLostCount_ = 0;
        streamCount_     = 0;
        streamHead_      = 0;
        streamTail_      = 0;
        nextStreamPopMs_ = nowMs;
    } else {
        if (streamSeqInit_) {
            uint8_t gap = static_cast<uint8_t>(seq - lastStreamSeq_ - 1U);
            if (gap > 0 && gap < 64) {
                streamLostCount_ += gap;
            }
        }
        lastStreamSeq_ = seq;
        streamSeqInit_ = true;
        ++streamRxCount_;

        if (streamCount_ == STREAM_RING_CAP) {
            streamTail_ = static_cast<uint8_t>((streamTail_ + 1U) % STREAM_RING_CAP);
            --streamCount_;
        }
        memcpy(streamRing_[streamHead_], data1024, 1024);
        streamHead_ = static_cast<uint8_t>((streamHead_ + 1U) % STREAM_RING_CAP);
        ++streamCount_;

        if (streamBuffering_ && streamCount_ >= STREAM_PREBUF_TARGET) {
            streamBuffering_ = false;
            nextStreamPopMs_ = nowMs;
        }
    }

    lastStreamMs_ = nowMs;
    mode_         = AppMode::BITMAP;
}

void MiniGames::setTilt(float x, float y) {
    if (x < -1.0f) x = -1.0f;
    if (x >  1.0f) x =  1.0f;
    if (y < -1.0f) y = -1.0f;
    if (y >  1.0f) y =  1.0f;
    tiltX_ = x;
    tiltY_ = y;
}

void MiniGames::setExternalTilt(float x, float y, uint32_t nowMs) {
    setTilt(x, y);
    extTiltUntilMs_ = nowMs + 600UL;
}

bool MiniGames::isExternalTiltActive(uint32_t nowMs) const {
    return extTiltUntilMs_ != 0 && static_cast<int32_t>(nowMs - extTiltUntilMs_) < 0;
}

void MiniGames::resetJumpRound() {
    playerY_      = REST_Y_FP;
    playerVy_     = 0;
    obsX_         = SCREEN_WIDTH + 16;
    obsW_         = 8;
    obsH_         = 12;
    obsSpeed_     = 3;
    jumpScore_    = 0;
    jumpGameOver_ = false;
}

void MiniGames::resetReflexRound(uint32_t nowMs) {
    reflexState_     = ReflexState::WAIT;
    reflexTooEarly_  = false;
    lastReflexMs_    = 0;
    reflexTriggerMs_ = nowMs + static_cast<uint32_t>(random(1500, 4200));
}

void MiniGames::resetFlappyRound() {
    flappyY_        = toFixed(28);
    flappyVy_       = 0;
    pipeX_[0]       = SCREEN_WIDTH + 12;
    pipeX_[1]       = SCREEN_WIDTH + 80;
    pipeGapY_[0]    = static_cast<uint8_t>(random(22, 44));
    pipeGapY_[1]    = static_cast<uint8_t>(random(22, 44));
    pipeScored_[0]  = false;
    pipeScored_[1]  = false;
    flappyScore_    = 0;
    flappyGameOver_ = false;
}

void MiniGames::resetStackerRound() {
    stackX_[0]      = 42;
    stackW_[0]      = 44;
    stackVisCount_  = 1;
    curBlockW_      = 44;
    curBlockX_      = STACK_MIN_X;
    curBlockDir_    = 1;
    curBlockSpeed_  = 2;
    stackScore_     = 0;
    stackGameOver_  = false;
}

void MiniGames::resetBreakoutRound(bool fullReset) {
    if (fullReset) {
        breakoutLives_    = 3;
        breakoutLevel_    = 1;
        breakoutScore_    = 0;
        breakoutGameOver_ = false;
        brickMask_        = 0x00FFFFFFUL;
    }
    paddleX_          = 51;
    breakoutLaunched_ = false;
    ballX_            = toFixed(paddleX_ + PADDLE_W / 2);
    ballY_            = toFixed(PADDLE_Y - 3);
    int16_t spd       = static_cast<int16_t>(toFixed(2) + (breakoutLevel_ - 1) * 4);
    ballVx_           = (random(0, 2) == 0) ? spd : -spd;
    ballVy_           = -spd;
}

void MiniGames::resetSpaceRound() {
    shipY_          = 36;
    spaceSpawnTick_ = 0;
    boomFrames_     = 0;
    spaceScore_     = 0;
    spaceGameOver_  = false;
    for (uint8_t i = 0; i < 3; ++i) bulletActive_[i] = false;
    for (uint8_t i = 0; i < 4; ++i) enemyActive_[i]  = false;
}

void MiniGames::onTap(uint32_t nowMs) {
    if (mode_ == AppMode::BITMAP) {
        exitToFace();
        return;
    }

    if (mode_ == AppMode::GAME_JUMP) {
        if (jumpGameOver_) {
            resetJumpRound();
        } else if (playerY_ >= REST_Y_FP - toFixed(1)) {
            playerVy_ = -112;
        }
        return;
    }

    if (mode_ == AppMode::GAME_REFLEX) {
        if (reflexState_ == ReflexState::WAIT) {
            reflexTooEarly_ = true;
            reflexState_    = ReflexState::RESULT;
        } else if (reflexState_ == ReflexState::GO) {
            uint32_t delta = nowMs - reflexTriggerMs_;
            lastReflexMs_  = (delta > 9999UL) ? 9999 : static_cast<uint16_t>(delta);
            if (bestReflexMs_ == 0 || lastReflexMs_ < bestReflexMs_) {
                bestReflexMs_ = lastReflexMs_;
                scoresDirty_  = true;
                saveHighScores();
            }
            reflexTooEarly_ = false;
            reflexState_    = ReflexState::RESULT;
        } else {
            resetReflexRound(nowMs);
        }
        return;
    }

    if (mode_ == AppMode::GAME_FLAPPY) {
        if (flappyGameOver_) {
            resetFlappyRound();
        } else {
            flappyVy_ = -52;
        }
        return;
    }

    if (mode_ == AppMode::GAME_STACKER) {
        if (stackGameOver_) {
            resetStackerRound();
            return;
        }
        int16_t prevX = stackX_[stackVisCount_ - 1];
        int16_t prevR = prevX + stackW_[stackVisCount_ - 1];
        int16_t curR  = curBlockX_ + curBlockW_;
        int16_t newL  = (curBlockX_ > prevX) ? curBlockX_ : prevX;
        int16_t newR  = (curR < prevR) ? curR : prevR;

        if (newR <= newL) {
            stackGameOver_ = true;
            saveHighScores();
            return;
        }

        uint8_t newW = static_cast<uint8_t>(newR - newL);
        if (stackVisCount_ < STACK_VIS) {
            stackX_[stackVisCount_] = newL;
            stackW_[stackVisCount_] = newW;
            ++stackVisCount_;
        } else {
            for (uint8_t i = 0; i < STACK_VIS - 1; ++i) {
                stackX_[i] = stackX_[i + 1];
                stackW_[i] = stackW_[i + 1];
            }
            stackX_[STACK_VIS - 1] = newL;
            stackW_[STACK_VIS - 1] = newW;
        }

        ++stackScore_;
        if (stackScore_ > bestStackScore_) {
            bestStackScore_ = stackScore_;
            scoresDirty_    = true;
        }
        curBlockW_     = newW;
        curBlockX_     = (stackScore_ & 1) ? (STACK_MAX_X - curBlockW_) : STACK_MIN_X;
        curBlockDir_   = (stackScore_ & 1) ? -1 : 1;
        curBlockSpeed_ = static_cast<uint8_t>(2 + (stackScore_ / 5));
        if (curBlockSpeed_ > 5) curBlockSpeed_ = 5;
        return;
    }

    if (mode_ == AppMode::GAME_BREAKOUT) {
        if (breakoutGameOver_) {
            resetBreakoutRound(true);
        } else if (!breakoutLaunched_) {
            breakoutLaunched_ = true;
        }
        return;
    }

    if (mode_ == AppMode::GAME_SPACE) {
        if (spaceGameOver_) {
            resetSpaceRound();
            return;
        }
        for (uint8_t i = 0; i < 3; ++i) {
            if (!bulletActive_[i]) {
                bulletActive_[i] = true;
                bulletX_[i]      = 17;
                bulletY_[i]      = shipY_;
                break;
            }
        }
    }
}

void MiniGames::updateAndRender(U8G2& display, uint32_t nowMs) {
    switch (mode_) {
        case AppMode::BITMAP: {
            if (streamActive_ && (nowMs - lastStreamMs_ >= 10000UL)) {
                exitToFace();
                break;
            }
            uint32_t periodMs = 1000UL / (streamFps_ >= 4 ? streamFps_ : 12);
            if (streamActive_ && streamBuffering_) {
                if (streamCount_ > 0 && static_cast<uint32_t>(nowMs - lastStreamMs_) >= 250UL) {
                    streamBuffering_ = false;
                    nextStreamPopMs_ = nowMs;
                }
            }
            if (streamActive_ && !streamBuffering_) {
                if (streamCount_ == 0) {
                    if (static_cast<uint32_t>(nowMs - lastStreamMs_) >= 250UL) {
                        streamBuffering_ = true;
                    }
                } else if (static_cast<int32_t>(nowMs - nextStreamPopMs_) >= 0) {
                    memcpy(customBitmap_, streamRing_[streamTail_], 1024);
                    streamTail_ = static_cast<uint8_t>((streamTail_ + 1U) % STREAM_RING_CAP);
                    --streamCount_;
                    nextStreamPopMs_ += periodMs;
                    if (static_cast<int32_t>(nowMs - nextStreamPopMs_) >= static_cast<int32_t>(periodMs * 2UL)) {
                        nextStreamPopMs_ = nowMs + periodMs;
                    }
                }
            }
            display.clearBuffer();
            display.setDrawColor(1);
            if (hasBitmap_) {
                display.drawXBM(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, customBitmap_);
            }
            if (streamActive_ && streamBuffering_) {
                display.setDrawColor(0);
                display.drawBox(105, 0, 23, 9);
                display.setDrawColor(1);
                display.drawFrame(105, 0, 23, 9);
                display.setFont(u8g2_font_4x6_tf);
                display.drawStr(108, 7, "BUF");
            }
            display.sendBuffer();
            break;
        }
        case AppMode::GAME_JUMP:
            renderJump(display);
            break;
        case AppMode::GAME_REFLEX:
            renderReflex(display, nowMs);
            break;
        case AppMode::GAME_FLAPPY:
            renderFlappy(display);
            break;
        case AppMode::GAME_STACKER:
            renderStacker(display);
            break;
        case AppMode::GAME_BREAKOUT:
            renderBreakout(display);
            break;
        case AppMode::GAME_SPACE:
            renderSpace(display);
            break;
        default:
            break;
    }
}

void MiniGames::renderJump(U8G2& display) {
    if (!jumpGameOver_) {
        playerY_  += playerVy_;
        playerVy_ += 11;
        if (playerY_ >= REST_Y_FP) {
            playerY_  = REST_Y_FP;
            playerVy_ = 0;
        }

        obsX_ -= static_cast<int16_t>(obsSpeed_);
        if (obsX_ + obsW_ < 0) {
            obsX_ = SCREEN_WIDTH + static_cast<int16_t>(random(0, 28));
            obsW_ = static_cast<uint8_t>(random(7, 12));
            obsH_ = static_cast<uint8_t>(random(10, 18));
            ++jumpScore_;
            if (jumpScore_ > bestJumpScore_) {
                bestJumpScore_ = jumpScore_;
                scoresDirty_   = true;
            }
            obsSpeed_ = static_cast<uint8_t>(3 + (jumpScore_ / 6));
            if (obsSpeed_ > 6) obsSpeed_ = 6;
        }

        int16_t py   = toPx(playerY_);
        int16_t obsY = GROUND_Y - static_cast<int16_t>(obsH_);
        bool hitX = (PLAYER_X + PLAYER_SZ - 2 > obsX_) && (PLAYER_X + 2 < obsX_ + obsW_);
        bool hitY = (py + PLAYER_SZ - 1 > obsY);
        if (hitX && hitY) {
            jumpGameOver_ = true;
            saveHighScores();
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    char hud[24];
    snprintf(hud, sizeof(hud), "SC:%u  HI:%u",
             static_cast<unsigned>(jumpScore_),
             static_cast<unsigned>(bestJumpScore_));
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(4, 10, hud);
    display.drawLine(0, GROUND_Y, SCREEN_WIDTH - 1, GROUND_Y);

    int16_t py = toPx(playerY_);
    display.drawRBox(PLAYER_X, py, PLAYER_SZ, PLAYER_SZ, 3);
    display.setDrawColor(0);
    display.drawBox(PLAYER_X + 3, py + 3, 2, 4);
    display.drawBox(PLAYER_X + 7, py + 3, 2, 4);
    display.setDrawColor(1);

    display.drawRBox(obsX_, GROUND_Y - obsH_, obsW_, obsH_, 2);

    if (jumpGameOver_) {
        display.setDrawColor(0);
        display.drawRBox(18, 17, 92, 26, 4);
        display.setDrawColor(1);
        display.drawRFrame(18, 17, 92, 26, 4);
        display.drawStr(37, 29, "GAME OVER");
        display.drawStr(28, 40, "TAP TO RETRY");
    }

    display.sendBuffer();
}

void MiniGames::renderReflex(U8G2& display, uint32_t nowMs) {
    if (reflexState_ == ReflexState::WAIT &&
        static_cast<int32_t>(nowMs - reflexTriggerMs_) >= 0) {
        reflexState_ = ReflexState::GO;
    }

    display.clearBuffer();
    display.setDrawColor(1);
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(16, 11, "REACTION REFLEX");

    if (reflexState_ == ReflexState::WAIT) {
        display.drawRFrame(14, 18, 100, 32, 5);
        display.drawStr(42, 37, "WAIT...");
    } else if (reflexState_ == ReflexState::GO) {
        display.drawRBox(10, 16, 108, 36, 6);
        display.setDrawColor(0);
        display.drawStr(37, 38, "TAP NOW!!");
        display.setDrawColor(1);
    } else {
        char line1[24];
        char line2[24];
        if (reflexTooEarly_) {
            snprintf(line1, sizeof(line1), "TOO EARLY!");
        } else {
            snprintf(line1, sizeof(line1), "%u ms", static_cast<unsigned>(lastReflexMs_));
        }
        if (bestReflexMs_ > 0) {
            snprintf(line2, sizeof(line2), "BEST:%ums  TAP", static_cast<unsigned>(bestReflexMs_));
        } else {
            snprintf(line2, sizeof(line2), "TAP TO RETRY");
        }

        int16_t w1 = static_cast<int16_t>(strlen(line1) * 6);
        int16_t w2 = static_cast<int16_t>(strlen(line2) * 6);
        display.drawStr((SCREEN_WIDTH - w1) / 2, 34, line1);
        display.drawStr((SCREEN_WIDTH - w2) / 2, 52, line2);
    }

    display.sendBuffer();
}

void MiniGames::renderFlappy(U8G2& display) {
    constexpr int16_t BIRD_X = 24;
    constexpr int16_t BIRD_S = 9;
    constexpr int16_t PIPE_W = 10;
    constexpr int16_t GAP_H  = 25;

    if (!flappyGameOver_) {
        flappyY_  += flappyVy_;
        flappyVy_ += 7;
        if (flappyVy_ > 64) flappyVy_ = 64;

        int16_t by = toPx(flappyY_);
        if (by < 12 || by + BIRD_S >= SCREEN_HEIGHT) {
            flappyGameOver_ = true;
        }

        int16_t speed = (flappyScore_ >= 8) ? 3 : 2;
        for (uint8_t i = 0; i < 2; ++i) {
            pipeX_[i] -= speed;
            if (pipeX_[i] + PIPE_W < 0) {
                pipeX_[i]      = pipeX_[1 - i] + 68;
                pipeGapY_[i]   = static_cast<uint8_t>(random(24, 46));
                pipeScored_[i] = false;
            }
            if (!pipeScored_[i] && pipeX_[i] + PIPE_W < BIRD_X) {
                pipeScored_[i] = true;
                ++flappyScore_;
                if (flappyScore_ > bestFlappyScore_) {
                    bestFlappyScore_ = flappyScore_;
                    scoresDirty_     = true;
                }
            }

            // Pipe collision
            if (BIRD_X + BIRD_S - 1 > pipeX_[i] && BIRD_X + 1 < pipeX_[i] + PIPE_W) {
                int16_t topEnd = static_cast<int16_t>(pipeGapY_[i]) - GAP_H / 2;
                int16_t botBeg = static_cast<int16_t>(pipeGapY_[i]) + GAP_H / 2;
                if (by + 1 < topEnd || by + BIRD_S - 1 > botBeg) {
                    flappyGameOver_ = true;
                    saveHighScores();
                }
            }
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    char hud[24];
    snprintf(hud, sizeof(hud), "FLAPPY %u  HI:%u",
             static_cast<unsigned>(flappyScore_),
             static_cast<unsigned>(bestFlappyScore_));
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(3, 8, hud);
    display.drawLine(0, 10, SCREEN_WIDTH - 1, 10);

    // Pipes
    for (uint8_t i = 0; i < 2; ++i) {
        int16_t topEnd = static_cast<int16_t>(pipeGapY_[i]) - GAP_H / 2;
        int16_t botBeg = static_cast<int16_t>(pipeGapY_[i]) + GAP_H / 2;
        if (topEnd > 11) {
            display.drawBox(pipeX_[i], 11, PIPE_W, topEnd - 11);
        }
        if (botBeg < SCREEN_HEIGHT) {
            display.drawBox(pipeX_[i], botBeg, PIPE_W, SCREEN_HEIGHT - botBeg);
        }
    }

    // Cute Mochi flyer
    int16_t by = toPx(flappyY_);
    if (by < 11) by = 11;
    if (by > SCREEN_HEIGHT - BIRD_S) by = SCREEN_HEIGHT - BIRD_S;
    display.drawRBox(BIRD_X, by, BIRD_S, BIRD_S, 2);
    display.setDrawColor(0);
    display.drawBox(BIRD_X + 5, by + 2, 2, 2);
    display.setDrawColor(1);
    if (flappyVy_ < 0) {
        display.drawBox(BIRD_X - 2, by + 3, 2, 3);
    }

    if (flappyGameOver_) {
        display.setDrawColor(0);
        display.drawRBox(20, 20, 88, 24, 4);
        display.setDrawColor(1);
        display.drawRFrame(20, 20, 88, 24, 4);
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(37, 31, "GAME OVER");
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(34, 40, "TAP TO RETRY");
    }

    display.sendBuffer();
}

void MiniGames::renderStacker(U8G2& display) {
    if (!stackGameOver_) {
        curBlockX_ += static_cast<int16_t>(curBlockDir_) * static_cast<int16_t>(curBlockSpeed_);
        if (curBlockX_ <= STACK_MIN_X) {
            curBlockX_   = STACK_MIN_X;
            curBlockDir_ = 1;
        } else if (curBlockX_ + curBlockW_ >= STACK_MAX_X) {
            curBlockX_   = STACK_MAX_X - curBlockW_;
            curBlockDir_ = -1;
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    char hud[24];
    snprintf(hud, sizeof(hud), "STACK %u  HI:%u",
             static_cast<unsigned>(stackScore_),
             static_cast<unsigned>(bestStackScore_));
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(4, 8, hud);
    display.drawLine(STACK_MIN_X - 2, 11, STACK_MIN_X - 2, SCREEN_HEIGHT - 1);
    display.drawLine(STACK_MAX_X + 1, 11, STACK_MAX_X + 1, SCREEN_HEIGHT - 1);

    // Draw stacked blocks from bottom up
    for (uint8_t i = 0; i < stackVisCount_; ++i) {
        int16_t y = SCREEN_HEIGHT - 2 - static_cast<int16_t>((i + 1) * (STACK_H + 1));
        display.drawRBox(stackX_[i], y, stackW_[i], STACK_H, 1);
    }

    // Moving active block directly above top layer
    if (!stackGameOver_) {
        int16_t curY = SCREEN_HEIGHT - 2 - static_cast<int16_t>((stackVisCount_ + 1) * (STACK_H + 1));
        if (curY < 13) curY = 13;
        display.drawRFrame(curBlockX_, curY, curBlockW_, STACK_H, 1);
        display.drawBox(curBlockX_ + 1, curY + 1, curBlockW_ - 2, STACK_H - 2);
    } else {
        display.setDrawColor(0);
        display.drawRBox(20, 20, 88, 24, 4);
        display.setDrawColor(1);
        display.drawRFrame(20, 20, 88, 24, 4);
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(37, 31, "GAME OVER");
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(34, 40, "TAP TO RETRY");
    }

    display.sendBuffer();
}

void MiniGames::renderBreakout(U8G2& display) {
    if (!breakoutGameOver_) {
        // Tilt steers paddle smoothly
        int16_t targetPad = 64 + static_cast<int16_t>(tiltX_ * 56.0f) - (PADDLE_W / 2);
        if (targetPad < 2) targetPad = 2;
        if (targetPad > SCREEN_WIDTH - PADDLE_W - 2) targetPad = SCREEN_WIDTH - PADDLE_W - 2;
        paddleX_ += (targetPad - paddleX_) / 2;

        if (!breakoutLaunched_) {
            ballX_ = toFixed(paddleX_ + PADDLE_W / 2);
            ballY_ = toFixed(PADDLE_Y - 3);
        } else {
            ballX_ += ballVx_;
            ballY_ += ballVy_;

            int16_t bx = toPx(ballX_);
            int16_t by = toPx(ballY_);

            if (bx <= 2) {
                ballX_  = toFixed(2);
                ballVx_ = abs(ballVx_);
            } else if (bx >= SCREEN_WIDTH - 3) {
                ballX_  = toFixed(SCREEN_WIDTH - 3);
                ballVx_ = -abs(ballVx_);
            }
            if (by <= 11) {
                ballY_  = toFixed(11);
                ballVy_ = abs(ballVy_);
            }

            // Paddle hit
            if (ballVy_ > 0 && by >= PADDLE_Y - 2 && by <= PADDLE_Y + 3 &&
                bx >= paddleX_ - 2 && bx <= paddleX_ + PADDLE_W + 2) {
                ballY_  = toFixed(PADDLE_Y - 3);
                ballVy_ = -abs(ballVy_);
                int16_t hitOffset = bx - (paddleX_ + PADDLE_W / 2);
                ballVx_ = static_cast<int16_t>(hitOffset * 3);
                if (abs(ballVx_) < 12) ballVx_ = (hitOffset >= 0) ? 14 : -14;
                if (ballVx_ > 44) ballVx_ = 44;
                if (ballVx_ < -44) ballVx_ = -44;
            }

            // Brick collision (3 rows x 8 cols)
            for (uint8_t r = 0; r < 3; ++r) {
                for (uint8_t c = 0; c < 8; ++c) {
                    uint8_t idx = static_cast<uint8_t>(r * 8 + c);
                    if ((brickMask_ & (1UL << idx)) == 0) continue;
                    int16_t rx = 4 + static_cast<int16_t>(c * 15);
                    int16_t ry = 13 + static_cast<int16_t>(r * 6);
                    if (bx >= rx - 1 && bx <= rx + 14 && by >= ry - 1 && by <= ry + 4) {
                        brickMask_ &= ~(1UL << idx);
                        ballVy_     = -ballVy_;
                        ++breakoutScore_;
                        if (breakoutScore_ > bestBreakoutScore_) {
                            bestBreakoutScore_ = breakoutScore_;
                            scoresDirty_       = true;
                        }
                        if (brickMask_ == 0) {
                            ++breakoutLevel_;
                            brickMask_ = 0x00FFFFFFUL;
                            resetBreakoutRound(false);
                        }
                        r = 3;
                        break;
                    }
                }
            }

            // Missed ball
            if (by > SCREEN_HEIGHT + 2) {
                if (breakoutLives_ > 1) {
                    --breakoutLives_;
                    resetBreakoutRound(false);
                } else {
                    breakoutLives_    = 0;
                    breakoutGameOver_ = true;
                    saveHighScores();
                }
            }
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    char hud[28];
    snprintf(hud, sizeof(hud), "BRK:%u  LV:%u  L:%u",
             static_cast<unsigned>(breakoutScore_),
             static_cast<unsigned>(breakoutLevel_),
             static_cast<unsigned>(breakoutLives_));
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(3, 8, hud);
    display.drawLine(0, 10, SCREEN_WIDTH - 1, 10);

    for (uint8_t r = 0; r < 3; ++r) {
        for (uint8_t c = 0; c < 8; ++c) {
            uint8_t idx = static_cast<uint8_t>(r * 8 + c);
            if (brickMask_ & (1UL << idx)) {
                display.drawRBox(4 + c * 15, 13 + r * 6, 13, 4, 1);
            }
        }
    }

    display.drawRBox(paddleX_, PADDLE_Y, PADDLE_W, 4, 2);
    display.drawDisc(toPx(ballX_), toPx(ballY_), 2);

    if (!breakoutLaunched_ && !breakoutGameOver_) {
        display.drawStr(24, 47, "TILT+TAP LAUNCH");
    } else if (breakoutGameOver_) {
        display.setDrawColor(0);
        display.drawRBox(20, 20, 88, 24, 4);
        display.setDrawColor(1);
        display.drawRFrame(20, 20, 88, 24, 4);
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(37, 31, "GAME OVER");
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(34, 40, "TAP TO RETRY");
    }

    display.sendBuffer();
}

void MiniGames::renderSpace(U8G2& display) {
    if (!spaceGameOver_) {
        int16_t targetY = 36 + static_cast<int16_t>(tiltY_ * 24.0f);
        if (targetY < 16) targetY = 16;
        if (targetY > 58) targetY = 58;
        shipY_ += (targetY - shipY_) / 2;

        // Advance lasers
        for (uint8_t i = 0; i < 3; ++i) {
            if (!bulletActive_[i]) continue;
            bulletX_[i] += 5;
            if (bulletX_[i] >= SCREEN_WIDTH) {
                bulletActive_[i] = false;
            }
        }

        // Spawn enemies
        ++spaceSpawnTick_;
        uint8_t spawnRate = (spaceScore_ >= 15) ? 14 : (spaceScore_ >= 6 ? 19 : 24);
        if (spaceSpawnTick_ >= spawnRate) {
            spaceSpawnTick_ = 0;
            for (uint8_t i = 0; i < 4; ++i) {
                if (!enemyActive_[i]) {
                    enemyActive_[i] = true;
                    enemyX_[i]      = SCREEN_WIDTH + 4;
                    enemyY_[i]      = static_cast<int16_t>(random(16, 58));
                    enemyType_[i]   = static_cast<uint8_t>(random(0, 2));
                    break;
                }
            }
        }

        // Advance enemies & check collisions
        for (uint8_t e = 0; e < 4; ++e) {
            if (!enemyActive_[e]) continue;
            int16_t spd = (spaceScore_ >= 12) ? 3 : 2;
            enemyX_[e] -= spd;

            if (enemyX_[e] < -6) {
                enemyActive_[e] = false;
                continue;
            }

            // Laser hit check
            bool destroyed = false;
            for (uint8_t b = 0; b < 3; ++b) {
                if (!bulletActive_[b]) continue;
                if (abs(bulletX_[b] - enemyX_[e]) <= 6 && abs(bulletY_[b] - enemyY_[e]) <= 5) {
                    bulletActive_[b] = false;
                    enemyActive_[e]  = false;
                    boomX_           = enemyX_[e];
                    boomY_           = enemyY_[e];
                    boomFrames_      = 4;
                    ++spaceScore_;
                    if (spaceScore_ > bestSpaceScore_) {
                        bestSpaceScore_ = spaceScore_;
                        scoresDirty_    = true;
                    }
                    destroyed = true;
                    break;
                }
            }
            if (destroyed) continue;

            // Ship hit check (ship at x=10, y=shipY_)
            if (enemyX_[e] <= 16 && enemyX_[e] >= 4 && abs(enemyY_[e] - shipY_) <= 6) {
                spaceGameOver_ = true;
                saveHighScores();
            }
        }

        if (boomFrames_ > 0) --boomFrames_;
    }

    display.clearBuffer();
    display.setDrawColor(1);

    char hud[24];
    snprintf(hud, sizeof(hud), "SPACE %u  HI:%u",
             static_cast<unsigned>(spaceScore_),
             static_cast<unsigned>(bestSpaceScore_));
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(3, 8, hud);
    display.drawLine(0, 10, SCREEN_WIDTH - 1, 10);

    // Starship triangle
    display.drawTriangle(6, shipY_ - 4, 6, shipY_ + 4, 15, shipY_);
    display.drawLine(3, shipY_, 5, shipY_);

    // Lasers
    for (uint8_t i = 0; i < 3; ++i) {
        if (bulletActive_[i]) {
            display.drawBox(bulletX_[i], bulletY_[i], 5, 2);
        }
    }

    // Enemies
    for (uint8_t i = 0; i < 4; ++i) {
        if (!enemyActive_[i]) continue;
        if (enemyType_[i] == 0) {
            display.drawDisc(enemyX_[i], enemyY_[i], 4);
        } else {
            display.drawRFrame(enemyX_[i] - 4, enemyY_[i] - 3, 9, 6, 2);
            display.drawBox(enemyX_[i] - 1, enemyY_[i] - 1, 3, 2);
        }
    }

    // Explosion sparkle
    if (boomFrames_ > 0) {
        display.drawLine(boomX_ - 4, boomY_ - 4, boomX_ + 4, boomY_ + 4);
        display.drawLine(boomX_ - 4, boomY_ + 4, boomX_ + 4, boomY_ - 4);
    }

    if (spaceGameOver_) {
        display.setDrawColor(0);
        display.drawRBox(20, 20, 88, 24, 4);
        display.setDrawColor(1);
        display.drawRFrame(20, 20, 88, 24, 4);
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(37, 31, "GAME OVER");
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(34, 40, "TAP TO RETRY");
    }

    display.sendBuffer();
}
