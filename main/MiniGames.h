#pragma once
#include <stdint.h>
#include <U8g2lib.h>
#include "Config.h"
#include "Types.h"

class MiniGames {
public:
    MiniGames();
    void begin();

    AppMode getMode() const { return mode_; }
    bool isStreaming() const { return streamActive_; }
    bool needsTilt() const {
        return mode_ == AppMode::GAME_BREAKOUT || mode_ == AppMode::GAME_SPACE;
    }

    void exitToFace();
    void startJumpGame(uint32_t nowMs);
    void startReflexGame(uint32_t nowMs);
    void startFlappyGame(uint32_t nowMs);
    void startStackerGame(uint32_t nowMs);
    void startBreakoutGame(uint32_t nowMs);
    void startSpaceGame(uint32_t nowMs);
    void cycleGame(uint32_t nowMs);
    void setCustomBitmap(const uint8_t* data1024);
    void setStreamFrame(const uint8_t* data1024, uint32_t nowMs);
    void pushStreamFrame(const uint8_t* data1024, uint8_t fps, uint8_t seq, uint32_t nowMs);

    uint32_t getStreamRxCount() const { return streamRxCount_; }
    uint32_t getStreamLostCount() const { return streamLostCount_; }
    uint8_t  getStreamBufCount() const { return streamCount_; }
    uint8_t  getStreamBufCap() const { return STREAM_RING_CAP; }

    void setTilt(float x, float y);
    void setExternalTilt(float x, float y, uint32_t nowMs);
    bool isExternalTiltActive(uint32_t nowMs) const;
    void onTap(uint32_t nowMs);
    void updateAndRender(U8G2& display, uint32_t nowMs);

    uint16_t getBestJumpScore() const { return bestJumpScore_; }
    uint16_t getBestReflexMs() const { return bestReflexMs_; }
    uint16_t getBestFlappyScore() const { return bestFlappyScore_; }
    uint16_t getBestStackScore() const { return bestStackScore_; }
    uint16_t getBestBreakoutScore() const { return bestBreakoutScore_; }
    uint16_t getBestSpaceScore() const { return bestSpaceScore_; }

private:
    enum class ReflexState : uint8_t {
        WAIT = 0,
        GO,
        RESULT
    };

    static constexpr uint8_t STREAM_RING_CAP      = 24;
    static constexpr uint8_t STREAM_PREBUF_TARGET = 8;

    AppMode  mode_;
    uint8_t  customBitmap_[1024];
    uint8_t  streamRing_[STREAM_RING_CAP][1024];
    uint8_t  streamHead_;
    uint8_t  streamTail_;
    uint8_t  streamCount_;
    uint8_t  streamFps_;
    uint32_t nextStreamPopMs_;
    bool     streamBuffering_;
    bool     streamSeqInit_;
    uint8_t  lastStreamSeq_;
    uint32_t streamRxCount_;
    uint32_t streamLostCount_;
    bool     hasBitmap_;
    bool     streamActive_;
    uint32_t lastStreamMs_;
    uint32_t extTiltUntilMs_;
    float    tiltX_;
    float    tiltY_;

    // 1. Mochi Jump
    int16_t  playerY_;
    int16_t  playerVy_;
    int16_t  obsX_;
    uint8_t  obsW_;
    uint8_t  obsH_;
    uint8_t  obsSpeed_;
    uint16_t jumpScore_;
    uint16_t bestJumpScore_;
    bool     jumpGameOver_;

    // 2. Reaction Reflex
    ReflexState reflexState_;
    uint32_t    reflexTriggerMs_;
    uint16_t    lastReflexMs_;
    uint16_t    bestReflexMs_;
    bool        reflexTooEarly_;

    // 3. Flappy Mochi
    int16_t  flappyY_;
    int16_t  flappyVy_;
    int16_t  pipeX_[2];
    uint8_t  pipeGapY_[2];
    bool     pipeScored_[2];
    uint16_t flappyScore_;
    uint16_t bestFlappyScore_;
    bool     flappyGameOver_;

    // 4. Tower Stacker
    static constexpr uint8_t STACK_VIS = 6;
    int16_t  stackX_[STACK_VIS];
    uint8_t  stackW_[STACK_VIS];
    uint8_t  stackVisCount_;
    int16_t  curBlockX_;
    uint8_t  curBlockW_;
    int8_t   curBlockDir_;
    uint8_t  curBlockSpeed_;
    uint16_t stackScore_;
    uint16_t bestStackScore_;
    bool     stackGameOver_;

    // 5. Tilt Breakout
    int16_t  paddleX_;
    int16_t  ballX_;
    int16_t  ballY_;
    int16_t  ballVx_;
    int16_t  ballVy_;
    uint32_t brickMask_;
    uint8_t  breakoutLives_;
    uint8_t  breakoutLevel_;
    bool     breakoutLaunched_;
    bool     breakoutGameOver_;
    uint16_t breakoutScore_;
    uint16_t bestBreakoutScore_;

    // 6. Space Shooter
    int16_t  shipY_;
    bool     bulletActive_[3];
    int16_t  bulletX_[3];
    int16_t  bulletY_[3];
    bool     enemyActive_[4];
    int16_t  enemyX_[4];
    int16_t  enemyY_[4];
    uint8_t  enemyType_[4];
    uint8_t  spaceSpawnTick_;
    int16_t  boomX_;
    int16_t  boomY_;
    uint8_t  boomFrames_;
    uint16_t spaceScore_;
    uint16_t bestSpaceScore_;
    bool     spaceGameOver_;
    bool     scoresDirty_;

    void saveHighScores();

    void resetJumpRound();
    void resetReflexRound(uint32_t nowMs);
    void resetFlappyRound();
    void resetStackerRound();
    void resetBreakoutRound(bool fullReset);
    void resetSpaceRound();

    void renderJump(U8G2& display);
    void renderReflex(U8G2& display, uint32_t nowMs);
    void renderFlappy(U8G2& display);
    void renderStacker(U8G2& display);
    void renderBreakout(U8G2& display);
    void renderSpace(U8G2& display);
};
