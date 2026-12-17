#include "EyeRenderer.h"
#include <stdio.h>
#include <string.h>

#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

#ifndef PROGMEM
#define PROGMEM
#endif
#ifndef pgm_read_byte
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))
#endif

// Tiny 16-entry sine table in Flash (0 bytes SRAM) for dizzy spiral & wavy mouth
static const int8_t SIN16_LUT[16] PROGMEM = {
    0, 49, 90, 117, 127, 117, 90, 49,
    0, -49, -90, -117, -127, -117, -90, -49
};

static inline int8_t fastSin16(uint8_t idx) {
    return static_cast<int8_t>(pgm_read_byte(&SIN16_LUT[idx & 0x0F]));
}

static inline int8_t fastCos16(uint8_t idx) {
    return static_cast<int8_t>(pgm_read_byte(&SIN16_LUT[(idx + 4) & 0x0F]));
}

EyeRenderer::EyeRenderer(U8G2& display) : display_(display) {}

void EyeRenderer::render(const EyePair& eyes,
                         const EyeParams& mouth,
                         EmotionID emotion,
                         uint16_t animPhaseMs,
                         const char* bannerText,
                         bool winkClosed,
                         uint16_t bannerElapsedMs,
                         uint16_t bannerRemainingMs,
                         bool bannerOnRight) {
    display_.clearBuffer();
    display_.setDrawColor(1);

    drawSingleEye(eyes.left, true, emotion, animPhaseMs, winkClosed);
    drawSingleEye(eyes.right, false, emotion, animPhaseMs, winkClosed);

    bool hasSpeech = (bannerText != nullptr && bannerText[0] != '\0');
    bool isTalking = hasSpeech && (emotion != EmotionID::EATING);

    // Mouth stays naturally centered; speech bubble docks cleanly at bottom-left or bottom-right
    drawMouth(mouth, emotion, animPhaseMs, isTalking);
    drawMoodParticles(eyes, emotion, animPhaseMs);

    if (hasSpeech) {
        drawBanner(bannerText, bannerElapsedMs, bannerRemainingMs, bannerOnRight);
    }

    display_.sendBuffer();
}

void EyeRenderer::drawSingleEye(const EyeParams& eye,
                                bool isLeft,
                                EmotionID emotion,
                                uint16_t animPhaseMs,
                                bool winkClosed) {
    switch (emotion) {
        case EmotionID::HAPPY:
        case EmotionID::EATING:
            drawHappyEye(eye);
            break;
        case EmotionID::WINK:
            if (!isLeft && winkClosed) {
                drawHappyEye(eye);
            } else {
                drawStandardEye(eye, isLeft, emotion);
            }
            break;
        case EmotionID::LOVE:
            drawHeartEye(eye, animPhaseMs);
            break;
        case EmotionID::DIZZY:
            drawDizzyEye(eye, isLeft, animPhaseMs);
            break;
        default:
            drawStandardEye(eye, isLeft, emotion);
            break;
    }
}

void EyeRenderer::drawStandardEye(const EyeParams& eye, bool isLeft, EmotionID emotion) {
    int16_t w  = toPx(eye.width);
    int16_t h  = toPx(eye.height);
    int16_t bx = toPx(eye.centerX) + toPx(eye.pupilOffsetX);
    int16_t by = toPx(eye.centerY) + toPx(eye.pupilOffsetY);

    if (w < 2) w = 2;
    if (h < 2) h = 2;

    display_.setDrawColor(1);

    // Peak-of-blink thin horizontal line
    if (h <= 4) {
        display_.drawRBox(bx - w / 2, by - 1, w, 3, 1);
        return;
    }

    int16_t minSide = (w < h) ? w : h;
    int16_t r = (eye.cornerRadius < 0)
                    ? static_cast<int16_t>((minSide * 45) / 100)
                    : toPx(eye.cornerRadius);
    int16_t maxR = (minSide / 2) - 1;
    if (r > maxR) r = maxR;
    if (r < 0) r = 0;

    int16_t x0 = bx - w / 2;
    int16_t y0 = by - h / 2;
    if (x0 < 0) x0 = 0;
    if (x0 > SCREEN_WIDTH - w) x0 = SCREEN_WIDTH - w;
    if (y0 < 0) y0 = 0;
    if (y0 > SCREEN_HEIGHT - h) y0 = SCREEN_HEIGHT - h;

    // Base glowing eye shape
    if (r > 0) {
        display_.drawRBox(x0, y0, w, h, r);
    } else {
        display_.drawBox(x0, y0, w, h);
    }

    // Surprised: shrunk inner pupil + kawaii sparkle catchlight
    if (emotion == EmotionID::SURPRISED) {
        int16_t pr = minSide / 6;
        if (pr < 3) pr = 3;
        int16_t px = x0 + w / 2 + toPx(eye.pupilOffsetX) / 4;
        int16_t py = y0 + h / 2 + toPx(eye.pupilOffsetY) / 4;
        display_.setDrawColor(0);
        display_.drawDisc(px, py, pr);
        display_.setDrawColor(1);
        display_.drawDisc(px - pr / 3 - 1, py - pr / 3 - 1, 1);
    } else if ((emotion == EmotionID::IDLE || emotion == EmotionID::HUNGRY ||
                emotion == EmotionID::WINK || emotion == EmotionID::SHY ||
                emotion == EmotionID::CRYING) && h >= 16) {
        // Glossy anime catchlight glint inside open eyes
        int16_t gx = x0 + 5 + toPx(eye.pupilOffsetX) / 6;
        int16_t gy = y0 + 5 + toPx(eye.pupilOffsetY) / 6;
        display_.setDrawColor(0);
        display_.drawBox(gx, gy, 3, 3);
        if (emotion == EmotionID::HUNGRY && h >= 22) {
            // Extra puppy-eye sparkle dot!
            display_.drawBox(x0 + w - 7, y0 + h - 8, 2, 2);
        }
        display_.setDrawColor(1);
    }

    // Top eyelid cover + sloped brow mask
    int16_t topPx = static_cast<int16_t>((static_cast<int32_t>(h) * eye.topEyelidCover) >> 8);
    int16_t slope = toPx(eye.topEyelidSlope);

    display_.setDrawColor(0);
    if (topPx > 0) {
        display_.drawBox(x0 - 2, y0 - 2, w + 4, topPx + 2);
    }

    if (slope != 0) {
        int16_t baseY  = y0 + topPx;
        int16_t outerX = isLeft ? (x0 - 2) : (x0 + w + 2);
        int16_t innerX = isLeft ? (x0 + w + 2) : (x0 - 2);

        if (slope > 0) {
            display_.drawTriangle(
                outerX, baseY - 2,
                innerX, baseY - 2,
                innerX, baseY + slope
            );
        } else {
            display_.drawTriangle(
                outerX, baseY - 2,
                innerX, baseY - 2,
                outerX, baseY - slope
            );
        }
    }

    // Bottom eyelid cover mask
    int16_t botPx = static_cast<int16_t>((static_cast<int32_t>(h) * eye.bottomEyelidCover) >> 8);
    if (botPx > 0) {
        display_.drawBox(x0 - 2, y0 + h - botPx, w + 4, botPx + 2);
    }

    display_.setDrawColor(1);
}

void EyeRenderer::drawHappyEye(const EyeParams& eye) {
    int16_t w  = toPx(eye.width);
    int16_t h  = toPx(eye.height);
    int16_t bx = toPx(eye.centerX) + toPx(eye.pupilOffsetX);
    int16_t by = toPx(eye.centerY) + toPx(eye.pupilOffsetY);

    display_.setDrawColor(1);
    if (h <= 6) {
        display_.drawRBox(bx - w / 2, by - 1, w, 3, 1);
        return;
    }

    int16_t r = (w < h ? w : h) / 2;
    int16_t x0 = bx - w / 2;
    int16_t y0 = by - h / 2;

    display_.drawRBox(x0, y0, w, h, r);

    int16_t cutOffset = h / 4;
    if (cutOffset < 5) cutOffset = 5;
    display_.setDrawColor(0);
    display_.drawRBox(x0 - 2, y0 + cutOffset, w + 4, h, r);
    display_.setDrawColor(1);
}

void EyeRenderer::drawHeartEye(const EyeParams& eye, uint16_t animPhaseMs) {
    int16_t w  = toPx(eye.width);
    int16_t h  = toPx(eye.height);
    int16_t bx = toPx(eye.centerX) + toPx(eye.pupilOffsetX);
    int16_t by = toPx(eye.centerY) + toPx(eye.pupilOffsetY);

    display_.setDrawColor(1);
    if (h <= 6) {
        display_.drawRBox(bx - w / 2, by - 1, w, 3, 1);
        return;
    }

    uint16_t beatPhase = animPhaseMs & 0x03FF;
    int16_t pulse = 0;
    if (beatPhase < 120) {
        pulse = 3;
    } else if (beatPhase >= 190 && beatPhase < 310) {
        pulse = 2;
    }

    int16_t hw = w + pulse;
    int16_t hh = h + pulse;
    int16_t r  = hw / 4;
    if (r < 4) r = 4;

    int16_t lobeY = by - r / 2;
    display_.drawDisc(bx - r + 1, lobeY, r);
    display_.drawDisc(bx + r - 1, lobeY, r);
    display_.drawTriangle(
        bx - 2 * r + 1, lobeY + 1,
        bx + 2 * r - 1, lobeY + 1,
        bx, by + (hh * 2) / 5
    );

    display_.setDrawColor(0);
    display_.drawDisc(bx - r, lobeY - 2, 1);
    display_.setDrawColor(1);
}

void EyeRenderer::drawDizzyEye(const EyeParams& eye, bool isLeft, uint16_t animPhaseMs) {
    int16_t w  = toPx(eye.width);
    int16_t h  = toPx(eye.height);
    int16_t bx = toPx(eye.centerX) + toPx(eye.pupilOffsetX);
    int16_t by = toPx(eye.centerY) + toPx(eye.pupilOffsetY);

    display_.setDrawColor(1);
    if (h <= 6) {
        display_.drawRBox(bx - w / 2, by - 1, w, 3, 1);
        return;
    }

    int16_t maxR = ((w < h ? w : h) / 2) - 1;
    if (maxR < 6) maxR = 6;

    uint8_t baseAngle = static_cast<uint8_t>(animPhaseMs >> 5);
    int8_t  dir       = isLeft ? 1 : -1;

    constexpr uint8_t STEPS = 20;
    int16_t prevX = bx;
    int16_t prevY = by;

    for (uint8_t i = 1; i <= STEPS; ++i) {
        uint8_t angle = static_cast<uint8_t>(baseAngle + dir * i);
        int16_t rad   = 2 + ((maxR - 2) * i) / STEPS;
        int16_t curX  = bx + ((rad * fastCos16(angle)) >> 7);
        int16_t curY  = by + ((rad * fastSin16(angle)) >> 7);

        display_.drawLine(prevX, prevY, curX, curY);
        display_.drawLine(prevX + 1, prevY, curX + 1, curY);

        prevX = curX;
        prevY = curY;
    }
}

void EyeRenderer::drawMouth(const EyeParams& mouth, EmotionID emotion, uint16_t animPhaseMs, bool isTalking) {
    int16_t w  = toPx(mouth.width);
    int16_t h  = toPx(mouth.height);
    int16_t bx = toPx(mouth.centerX) + toPx(mouth.pupilOffsetX);
    int16_t by = toPx(mouth.centerY) + toPx(mouth.pupilOffsetY);

    if (w < 2) w = 2;
    if (h < 2) h = 2;
    display_.setDrawColor(1);

    if (isTalking) {
        // Syllable open/close mouth animation synchronized with comic speech bubble
        uint8_t step = static_cast<uint8_t>((animPhaseMs / 130U) % 3U);
        if (step == 0) {
            display_.drawDisc(bx, by, 4);
            display_.setDrawColor(0);
            display_.drawDisc(bx, by, 2);
            display_.setDrawColor(1);
        } else if (step == 1) {
            display_.drawRBox(bx - 6, by - 2, 12, 4, 2);
        } else {
            display_.drawRBox(bx - 5, by - 1, 10, 2, 1);
        }
        return;
    }

    if (emotion == EmotionID::HAPPY) {
        // Cheerful smile arc
        int16_t rad = w / 2;
        if (rad < 6) rad = 6;
        display_.drawDisc(bx, by - 2, rad);
        display_.setDrawColor(0);
        display_.drawDisc(bx, by - 5, rad);
        display_.drawBox(bx - rad - 1, by - rad - 3, rad * 2 + 2, rad + 1);
        display_.setDrawColor(1);
        return;
    }

    if (emotion == EmotionID::LOVE || emotion == EmotionID::WINK || emotion == EmotionID::SHY) {
        // Cute cat-mouth "w"
        display_.drawLine(bx - 6, by - 1, bx - 3, by + 2);
        display_.drawLine(bx - 3, by + 2, bx, by - 1);
        display_.drawLine(bx, by - 1, bx + 3, by + 2);
        display_.drawLine(bx + 3, by + 2, bx + 6, by - 1);
        return;
    }

    if (emotion == EmotionID::SURPRISED || emotion == EmotionID::HUNGRY) {
        // Hollow "o" mouth
        int16_t r = (w < h ? w : h) / 2;
        if (r < 4) r = 4;
        display_.drawDisc(bx, by, r);
        display_.setDrawColor(0);
        display_.drawDisc(bx, by, r - 2);
        display_.setDrawColor(1);
        return;
    }

    if (emotion == EmotionID::DIZZY || emotion == EmotionID::CRYING) {
        // Animated wavy "~" mouth
        uint8_t phase = static_cast<uint8_t>(animPhaseMs >> 6);
        int16_t xStart = bx - 8;
        int16_t prevX  = xStart;
        int16_t prevY  = by + ((fastSin16(phase) * 2) >> 7);
        for (uint8_t i = 1; i <= 8; ++i) {
            int16_t cx = xStart + static_cast<int16_t>(i * 2);
            int16_t cy = by + ((fastSin16(phase + i * 2) * 2) >> 7);
            display_.drawLine(prevX, prevY, cx, cy);
            display_.drawLine(prevX, prevY + 1, cx, cy + 1);
            prevX = cx;
            prevY = cy;
        }
        return;
    }

    if (emotion == EmotionID::EATING) {
        // Rhythmic chomping nom-nom mouth
        bool openBite = (((animPhaseMs / 170U) & 0x01U) == 0U);
        if (openBite) {
            display_.drawDisc(bx, by, 5);
            display_.setDrawColor(0);
            display_.drawDisc(bx, by, 3);
            display_.setDrawColor(1);
        } else {
            display_.drawRBox(bx - 7, by - 1, 14, 3, 1);
        }
        return;
    }

    // Default proportional rounded pill (IDLE, ANGRY, SUS, SLEEPY)
    int16_t x0 = bx - w / 2;
    int16_t y0 = by - h / 2;
    if (x0 < 0) x0 = 0;
    if (x0 > SCREEN_WIDTH - w) x0 = SCREEN_WIDTH - w;
    if (y0 < 0) y0 = 0;
    if (y0 > SCREEN_HEIGHT - h) y0 = SCREEN_HEIGHT - h;

    int16_t minSide = (w < h) ? w : h;
    int16_t r = (minSide * 45) / 100;
    if (r > (minSide / 2) - 1) r = (minSide / 2) - 1;
    if (r < 0) r = 0;

    if (r > 0) {
        display_.drawRBox(x0, y0, w, h, r);
    } else {
        display_.drawBox(x0, y0, w, h);
    }
}

void EyeRenderer::drawMoodParticles(const EyePair& eyes, EmotionID emotion, uint16_t animPhaseMs) {
    display_.setDrawColor(1);

    if (emotion == EmotionID::SLEEPY) {
        drawSleepyParticles(eyes.right, animPhaseMs);
    } else if (emotion == EmotionID::CRYING) {
        drawCryingTears(eyes, animPhaseMs);
    } else if (emotion == EmotionID::SHY) {
        drawShyBlush(eyes, animPhaseMs);
    } else if (emotion == EmotionID::LOVE) {
        // Two tiny floating pixel hearts rising above eyes
        for (uint8_t i = 0; i < 2; ++i) {
            uint16_t p = (animPhaseMs + i * 650U) % 1300U;
            int16_t hy = 15 - static_cast<int16_t>(p / 100U);
            int16_t hx = (i == 0) ? 14 : 114;
            if (hy > 2) drawMiniHeart(hx, hy);
        }
    } else if (emotion == EmotionID::ANGRY) {
        // Pulsing anime anger vein "#" at top-right
        if (((animPhaseMs >> 8) & 0x01) == 0) {
            display_.drawLine(112, 6, 112, 14);
            display_.drawLine(116, 6, 116, 14);
            display_.drawLine(109, 9, 119, 9);
            display_.drawLine(109, 12, 119, 12);
        } else {
            display_.drawLine(111, 5, 111, 15);
            display_.drawLine(117, 5, 117, 15);
            display_.drawLine(108, 8, 120, 8);
            display_.drawLine(108, 13, 120, 13);
        }
    } else if (emotion == EmotionID::SURPRISED) {
        // Exclamation "!" pop at top-right
        display_.drawBox(116, 5, 3, 7);
        display_.drawBox(116, 14, 3, 2);
    } else if (emotion == EmotionID::SUS) {
        // Sliding sweat drop at right temple
        uint16_t p = animPhaseMs % 1200U;
        int16_t dy = 7 + static_cast<int16_t>(p / 120U);
        display_.drawDisc(116, dy, 2);
        display_.drawPixel(116, dy - 3);
    } else if (emotion == EmotionID::HUNGRY) {
        // Bobbing cookie/treat waiting at bottom-right
        int16_t bob = ((animPhaseMs >> 8) & 0x01) ? -1 : 1;
        drawCookie(112, 49 + bob, 6);
    } else if (emotion == EmotionID::EATING) {
        // Flying happy crumbs + cookie disappearing toward mouth
        uint16_t phase = animPhaseMs % 1400U;
        if (phase < 700U) {
            int16_t cx = 98 - static_cast<int16_t>(phase / 24U);
            int16_t r  = 5 - static_cast<int16_t>(phase / 220U);
            if (r >= 2) drawCookie(cx, 53, r);
        }
        uint8_t step = static_cast<uint8_t>((animPhaseMs / 170U) & 0x03U);
        display_.drawBox(50 - step * 3, 50 - step * 2, 2, 2);
        display_.drawBox(78 + step * 3, 50 - step * 2, 2, 2);
        display_.drawBox(64, 43 - step * 2, 2, 2);
    }
}

void EyeRenderer::drawMiniHeart(int16_t cx, int16_t cy) {
    display_.drawBox(cx - 3, cy - 1, 2, 2);
    display_.drawBox(cx + 1, cy - 1, 2, 2);
    display_.drawBox(cx - 2, cy, 5, 2);
    display_.drawPixel(cx, cy + 2);
}

void EyeRenderer::drawCookie(int16_t cx, int16_t cy, int16_t r) {
    display_.drawDisc(cx, cy, r);
    display_.setDrawColor(0);
    display_.drawPixel(cx - 2, cy - 1);
    display_.drawPixel(cx + 2, cy);
    display_.drawPixel(cx, cy + 2);
    display_.setDrawColor(1);
}

void EyeRenderer::drawSleepyParticles(const EyeParams& rightEye, uint16_t animPhaseMs) {
    display_.setDrawColor(1);
    int16_t baseX = toPx(rightEye.centerX) + toPx(rightEye.pupilOffsetX) + toPx(rightEye.width) / 2 - 2;
    int16_t baseY = toPx(rightEye.centerY) + toPx(rightEye.pupilOffsetY) - 6;

    for (uint8_t i = 0; i < 3; ++i) {
        uint16_t phase = (animPhaseMs + i * 700U) % 2100U;
        uint8_t  rise  = static_cast<uint8_t>(phase / 95U);
        int16_t  zx    = baseX + static_cast<int16_t>(i * 5) + ((rise >> 2) & 0x03);
        int16_t  zy    = baseY - static_cast<int16_t>(rise);
        uint8_t  size  = (i == 2) ? 5 : 4;

        if (zx < SCREEN_WIDTH - size - 1 && zy > 1) {
            drawTinyZ(zx, zy, size);
        }
    }
}

void EyeRenderer::drawCryingTears(const EyePair& eyes, uint16_t animPhaseMs) {
    display_.setDrawColor(1);
    const EyeParams* pair[2] = { &eyes.left, &eyes.right };

    for (uint8_t e = 0; e < 2; ++e) {
        int16_t cx    = toPx(pair[e]->centerX) + toPx(pair[e]->pupilOffsetX);
        int16_t baseY = toPx(pair[e]->centerY) + toPx(pair[e]->pupilOffsetY) + toPx(pair[e]->height) / 2 + 2;

        for (uint8_t d = 0; d < 2; ++d) {
            uint16_t phase = (animPhaseMs + e * 320U + d * 450U) % 900U;
            int16_t  dropY = baseY + static_cast<int16_t>(phase / 42U);
            int16_t  dropX = cx + (d == 0 ? -4 : 4);
            if (dropY < SCREEN_HEIGHT - 3) {
                display_.drawDisc(dropX, dropY, 2);
                display_.drawPixel(dropX, dropY - 3);
            }
        }
    }
}

void EyeRenderer::drawShyBlush(const EyePair& eyes, uint16_t animPhaseMs) {
    display_.setDrawColor(1);
    uint8_t len = ((animPhaseMs >> 8) & 0x01) ? 4 : 3;
    const EyeParams* pair[2] = { &eyes.left, &eyes.right };

    for (uint8_t e = 0; e < 2; ++e) {
        int16_t w  = toPx(pair[e]->width);
        int16_t h  = toPx(pair[e]->height);
        if (w < 2) w = 2;
        if (h < 2) h = 2;
        int16_t bx = toPx(pair[e]->centerX) + toPx(pair[e]->pupilOffsetX);
        int16_t by = toPx(pair[e]->centerY) + toPx(pair[e]->pupilOffsetY);
        int16_t x0 = bx - w / 2;
        int16_t y0 = by - h / 2;
        if (x0 < 0) x0 = 0;
        if (x0 > SCREEN_WIDTH - w) x0 = SCREEN_WIDTH - w;
        if (y0 < 0) y0 = 0;
        if (y0 > SCREEN_HEIGHT - h) y0 = SCREEN_HEIGHT - h;

        int16_t outerX = (e == 0) ? (x0 - 2) : (x0 + w - 9);
        if (outerX < 1) outerX = 1;
        if (outerX > SCREEN_WIDTH - 12) outerX = SCREEN_WIDTH - 12;

        int16_t y = y0 + h + 2;
        if (y > SCREEN_HEIGHT - len - 1) y = SCREEN_HEIGHT - len - 1;

        for (uint8_t s = 0; s < 3; ++s) {
            int16_t sx = outerX + static_cast<int16_t>(s * 4);
            display_.drawLine(sx, y + len, sx + 2, y);
        }
    }
}

void EyeRenderer::drawTinyZ(int16_t x, int16_t y, uint8_t size) {
    display_.drawLine(x, y, x + size, y);
    display_.drawLine(x + size, y, x, y + size);
    display_.drawLine(x, y + size, x + size, y + size);
}

void EyeRenderer::drawBanner(const char* bannerText,
                             uint16_t elapsedMs,
                             uint16_t remainingMs,
                             bool dockRight) {
    size_t len = strlen(bannerText);
    if (len == 0) return;
    if (len > BANNER_BUF_SIZE - 1) len = BANNER_BUF_SIZE - 1;

    constexpr int16_t LEFT_ANCHOR  = 47;
    constexpr int16_t RIGHT_ANCHOR = 81;
    int16_t fullX = dockRight ? RIGHT_ANCHOR : 1;
    int16_t fullY = 48;
    int16_t fullW = 46;
    int16_t fullH = 14;

    char line1[11];
    char line2[11];
    line1[0] = '\0';
    line2[0] = '\0';

    bool useSmallFont = (len > 7);
    if (!useSmallFont) {
        // Fits on 1 crisp 5x7 line
        strncpy(line1, bannerText, sizeof(line1) - 1);
        line1[sizeof(line1) - 1] = '\0';
        fullW = static_cast<int16_t>(len * 5 + 8);
    } else {
        // Auto-shrink to 4x6 and wrap cleanly up to 2 lines (10 chars/line)
        size_t split = 10;
        if (len > 10) {
            for (size_t i = 10; i > 0; --i) {
                if (bannerText[i] == ' ') {
                    split = i;
                    break;
                }
            }
        } else {
            split = len;
        }
        if (split > 10) split = 10;
        memcpy(line1, bannerText, split);
        line1[split] = '\0';

        size_t restStart = split;
        while (restStart < len && bannerText[restStart] == ' ') {
            ++restStart;
        }
        if (restStart < len) {
            size_t rem = len - restStart;
            if (rem > 10) rem = 10;
            memcpy(line2, bannerText + restStart, rem);
            line2[rem] = '\0';
        }

        if (line2[0] != '\0') {
            fullW = 46;
            fullY = 44;
            fullH = 19;
        } else {
            fullW = static_cast<int16_t>(strlen(line1) * 4 + 8);
            fullY = 49;
            fullH = 12;
        }
    }

    if (!dockRight) {
        fullX = LEFT_ANCHOR - fullW;
        if (fullX < 1) fullX = 1;
    } else {
        fullX = RIGHT_ANCHOR;
        if (fullX + fullW > SCREEN_WIDTH - 1) fullX = SCREEN_WIDTH - 1 - fullW;
    }

    // Comic inflate-in from mouth tail (0-110ms) and deflate-out before expiry (last 90ms)
    int16_t scalePct = 100;
    int8_t  popY     = 0;
    if (elapsedMs < 35U) {
        scalePct = 42;
        popY     = 2;
    } else if (elapsedMs < 75U) {
        scalePct = 78;
        popY     = 0;
    } else if (elapsedMs < 110U) {
        scalePct = 105;
        popY     = -1;
    } else if (remainingMs < 35U) {
        scalePct = 38;
        popY     = 2;
    } else if (remainingMs < 65U) {
        scalePct = 62;
        popY     = 1;
    } else if (remainingMs < 90U) {
        scalePct = 84;
        popY     = 0;
    }

    int16_t drawW = static_cast<int16_t>((fullW * scalePct) / 100);
    int16_t drawH = static_cast<int16_t>((fullH * scalePct) / 100);
    if (drawW < 10) drawW = 10;
    if (drawW > 46) drawW = 46;
    if (drawH < 8)  drawH = 8;
    if (drawH > fullH + 1) drawH = static_cast<int16_t>(fullH + 1);

    int16_t drawX = fullX;
    if (!dockRight) {
        drawX = static_cast<int16_t>((fullX + fullW) - drawW);
        if (drawX < 1) drawX = 1;
    } else {
        drawX = fullX;
        if (drawX + drawW > SCREEN_WIDTH - 1) drawX = SCREEN_WIDTH - 1 - drawW;
    }

    int16_t drawY = static_cast<int16_t>(fullY + (fullH - drawH) / 2 + popY);
    if (drawY < 38) drawY = 38;
    if (drawY + drawH > SCREEN_HEIGHT) drawY = SCREEN_HEIGHT - drawH;

    int16_t radius = (drawH >= 12) ? 3 : 2;
    display_.setDrawColor(0);
    display_.drawRBox(drawX, drawY, drawW, drawH, radius);
    display_.setDrawColor(1);
    display_.drawRFrame(drawX, drawY, drawW, drawH, radius);

    // Hollow comic pointer tail pointing toward the centered mouth
    int16_t tailMidY = static_cast<int16_t>(55 + popY);
    if (tailMidY < drawY + 4) tailMidY = drawY + 4;
    if (tailMidY > drawY + drawH - 4) tailMidY = drawY + drawH - 4;
    if (!dockRight) {
        int16_t boxRight = drawX + drawW - 1;
        int16_t tailTip  = boxRight + 5;
        display_.setDrawColor(0);
        display_.drawTriangle(tailTip - 1, tailMidY, boxRight - 1, tailMidY - 3, boxRight - 1, tailMidY + 2);
        display_.setDrawColor(1);
        display_.drawLine(boxRight, tailMidY - 3, tailTip, tailMidY);
        display_.drawLine(boxRight, tailMidY + 2, tailTip, tailMidY);
    } else {
        int16_t boxLeft = drawX;
        int16_t tailTip = boxLeft - 5;
        display_.setDrawColor(0);
        display_.drawTriangle(tailTip + 1, tailMidY, boxLeft + 1, tailMidY - 3, boxLeft + 1, tailMidY + 2);
        display_.setDrawColor(1);
        display_.drawLine(boxLeft, tailMidY - 3, tailTip, tailMidY);
        display_.drawLine(boxLeft, tailMidY + 2, tailTip, tailMidY);
    }

    // Reveal text once bubble has inflated open, hide cleanly before deflate ends
    if (elapsedMs >= 65U && remainingMs >= 55U) {
        size_t maxChars = 1U + static_cast<size_t>((elapsedMs - 65U) / 38U);
        char vis1[11];
        char vis2[11];
        size_t len1  = strlen(line1);
        size_t show1 = (maxChars < len1) ? maxChars : len1;
        memcpy(vis1, line1, show1);
        vis1[show1] = '\0';

        size_t remChars = (maxChars > len1) ? (maxChars - len1) : 0U;
        size_t len2     = strlen(line2);
        size_t show2    = (remChars < len2) ? remChars : len2;
        memcpy(vis2, line2, show2);
        vis2[show2] = '\0';

        if (!useSmallFont) {
            display_.setFont(u8g2_font_5x7_tf);
            display_.drawStr(drawX + 4, drawY + 10, vis1);
        } else {
            display_.setFont(u8g2_font_4x6_tf);
            if (line2[0] != '\0') {
                display_.drawStr(drawX + 3, drawY + 8, vis1);
                display_.drawStr(drawX + 3, drawY + 16, vis2);
            } else {
                display_.drawStr(drawX + 4, drawY + 8, vis1);
            }
        }
    }
}

void EyeRenderer::setContrast(uint8_t value) {
    display_.setContrast(value);
}

void EyeRenderer::setFlip(bool flipped) {
    display_.setFlipMode(flipped ? 1 : 0);
}

void EyeRenderer::renderOtaProgress(uint8_t percent, const char* title) {
    if (percent > 100) percent = 100;

    display_.clearBuffer();
    display_.setDrawColor(1);
    display_.setFont(u8g2_font_6x10_tf);

    const char* label = (title != nullptr) ? title : "OTA UPDATE";
    int16_t titleW = static_cast<int16_t>(strlen(label) * 6);
    int16_t titleX = (SCREEN_WIDTH - titleW) / 2;
    if (titleX < 0) titleX = 0;
    display_.drawStr(titleX, 20, label);

    constexpr int16_t BAR_X = 14;
    constexpr int16_t BAR_Y = 28;
    constexpr int16_t BAR_W = 100;
    constexpr int16_t BAR_H = 12;
    display_.drawRFrame(BAR_X, BAR_Y, BAR_W, BAR_H, 3);

    int16_t fillW = static_cast<int16_t>(((BAR_W - 4) * percent) / 100);
    if (fillW > 0) {
        display_.drawBox(BAR_X + 2, BAR_Y + 2, fillW, BAR_H - 4);
    }

    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%u%%", static_cast<unsigned>(percent));
    int16_t pctW = static_cast<int16_t>(strlen(pctBuf) * 6);
    display_.drawStr((SCREEN_WIDTH - pctW) / 2, 54, pctBuf);

    display_.sendBuffer();
}

void EyeRenderer::renderBitmap(const uint8_t* xbm1024) {
    if (xbm1024 == nullptr) return;
    display_.clearBuffer();
    display_.setDrawColor(1);
    display_.drawXBM(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, xbm1024);
    display_.sendBuffer();
}
