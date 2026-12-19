#include "OledMenu.h"
#include <stdio.h>
#include <string.h>

namespace {
constexpr uint32_t MENU_TIMEOUT_MS = 7000UL;
constexpr uint8_t  VISIBLE_ROWS    = 3;
} // namespace

OledMenu::OledMenu()
    : open_(false),
      page_(MenuPage::MAIN),
      cursor_(0),
      scrollTop_(0),
      lastActivityMs_(0) {}

void OledMenu::open(uint32_t nowMs) {
    open_           = true;
    page_           = MenuPage::MAIN;
    cursor_         = 0;
    scrollTop_      = 0;
    lastActivityMs_ = nowMs;
}

void OledMenu::openGames(uint32_t nowMs) {
    open_           = true;
    page_           = MenuPage::GAMES;
    cursor_         = 0;
    scrollTop_      = 0;
    lastActivityMs_ = nowMs;
}

void OledMenu::openBattery(uint32_t nowMs) {
    open_           = true;
    page_           = MenuPage::BATTERY;
    lastActivityMs_ = nowMs;
}

void OledMenu::close() {
    open_ = false;
}

uint8_t OledMenu::currentItemCount() const {
    return (page_ == MenuPage::GAMES) ? GAMES_COUNT : MAIN_COUNT;
}

void OledMenu::nextItem(uint32_t nowMs) {
    if (!open_) return;
    lastActivityMs_ = nowMs;
    uint8_t count = currentItemCount();
    cursor_ = static_cast<uint8_t>((cursor_ + 1) % count);
    if (cursor_ < scrollTop_) {
        scrollTop_ = cursor_;
    } else if (cursor_ >= scrollTop_ + VISIBLE_ROWS) {
        scrollTop_ = static_cast<uint8_t>(cursor_ - VISIBLE_ROWS + 1);
    }
}

void OledMenu::prevItem(uint32_t nowMs) {
    if (!open_) return;
    lastActivityMs_ = nowMs;
    uint8_t count = currentItemCount();
    cursor_ = (cursor_ == 0) ? static_cast<uint8_t>(count - 1) : static_cast<uint8_t>(cursor_ - 1);
    if (cursor_ < scrollTop_) {
        scrollTop_ = cursor_;
    } else if (cursor_ >= scrollTop_ + VISIBLE_ROWS) {
        scrollTop_ = static_cast<uint8_t>(cursor_ - VISIBLE_ROWS + 1);
    }
}

void OledMenu::touchActivity(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
}

void OledMenu::formatItem(uint8_t idx, const MenuStateView& st, char* buf, size_t len) const {
    if (page_ == MenuPage::GAMES) {
        switch (idx) {
            case 0: snprintf(buf, len, "Mochi Jump"); break;
            case 1: snprintf(buf, len, "Reaction Reflex"); break;
            case 2: snprintf(buf, len, "Flappy Mochi"); break;
            case 3: snprintf(buf, len, "Tower Stacker"); break;
            case 4: snprintf(buf, len, "Tilt Breakout"); break;
            case 5: snprintf(buf, len, "Space Shooter"); break;
            default: snprintf(buf, len, "< Back"); break;
        }
        return;
    }

    const char* bn = (st.botName != nullptr && st.botName[0] != '\0') ? st.botName : "MOCHI";
    switch (idx) {
        case 0: {
            const char* m = st.autoDemo ? "Demo" : (st.living ? "Living" : "Still");
            snprintf(buf, len, "Mode: %s", m);
            break;
        }
        case 1:
            snprintf(buf, len, "Next Mood");
            break;
        case 2:
            snprintf(buf, len, "Feed %.11s", bn);
            break;
        case 3: {
            const char* im = (st.imuMode == 1) ? "Desk" : ((st.imuMode == 2) ? "Key" : "Auto");
            snprintf(buf, len, "IMU: %s", im);
            break;
        }
        case 4:
            snprintf(buf, len, "Calibrate IMU");
            break;
        case 5:
            snprintf(buf, len, "Games >");
            break;
        case 6:
            snprintf(buf, len, "Clock & Weather");
            break;
        case 7:
            snprintf(buf, len, "Wi-Fi: %s", st.wifiOn ? "ON" : "OFF");
            break;
        case 8: {
            const char* br = (st.contrast <= 90) ? "Low" : ((st.contrast <= 190) ? "Med" : "High");
            snprintf(buf, len, "Bright: %s", br);
            break;
        }
        case 9:
            snprintf(buf, len, "Flip 180: %s", st.flipped ? "ON" : "OFF");
            break;
        case 10:
            if (st.battPresent) {
                snprintf(buf, len, "Batt: %u%% %.2fV",
                         static_cast<unsigned>(st.battPct),
                         static_cast<double>(st.battMv) / 1000.0);
            } else {
                snprintf(buf, len, "Batt: Not Wired");
            }
            break;
        case 11:
            snprintf(buf, len, "Replay Intro");
            break;
        default:
            snprintf(buf, len, "< Back");
            break;
    }
}

void OledMenu::updateAndRender(U8G2& display, uint32_t nowMs, const MenuStateView& st) {
    if (!open_) return;

    if (nowMs - lastActivityMs_ >= MENU_TIMEOUT_MS) {
        open_ = false;
        return;
    }

    display.clearBuffer();
    display.setDrawColor(1);

    if (page_ == MenuPage::BATTERY) {
        display.drawRBox(2, 1, SCREEN_WIDTH - 4, 13, 3);
        display.setDrawColor(0);
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(7, 11, "BATTERY INFO");
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(80, 10, "TAP=BACK");
        display.setDrawColor(1);

        if (!st.battPresent) {
            display.setFont(u8g2_font_6x10_tf);
            display.drawStr(14, 33, "Not Wired (GPIO0)");
            display.setFont(u8g2_font_5x7_tf);
            display.drawStr(12, 46, "Wire TP4056 + 100k");
        } else {
            // Battery gauge icon on left + % / Voltage / State on right
            display.drawRFrame(8, 22, 34, 18, 2);
            display.drawBox(42, 27, 3, 8);
            uint8_t pct = (st.battPct > 100) ? 100 : st.battPct;
            int16_t fillW = static_cast<int16_t>((static_cast<uint16_t>(pct) * 28U) / 100U);
            if (fillW > 0) {
                display.drawBox(11, 25, fillW, 12);
            }

            char pctBuf[16];
            snprintf(pctBuf, sizeof(pctBuf), "%u%%  %.2fV",
                     static_cast<unsigned>(pct),
                     static_cast<double>(st.battMv) / 1000.0);
            display.setFont(u8g2_font_6x10_tf);
            display.drawStr(52, 30, pctBuf);

            const char* bState = (st.battState != nullptr && st.battState[0] != '\0') ? st.battState : "Unknown";
            display.setFont(u8g2_font_5x7_tf);
            display.drawStr(52, 41, bState);
        }

        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(20, 60, "Tap / Hold -> Back");
        display.sendBuffer();
        return;
    }

    // Header bar
    const char* bn = (st.botName != nullptr && st.botName[0] != '\0') ? st.botName : "MOCHI";
    char title[18];
    if (page_ == MenuPage::GAMES) {
        snprintf(title, sizeof(title), "GAME MENU");
    } else {
        snprintf(title, sizeof(title), "%.10s MENU", bn);
    }

    display.drawRBox(2, 1, SCREEN_WIDTH - 4, 13, 3);
    display.setDrawColor(0);
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(7, 11, title);
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(84, 10, "HOLD=OK");
    display.setDrawColor(1);

    // Visible rows
    uint8_t count = currentItemCount();
    display.setFont(u8g2_font_6x10_tf);
    char line[24];
    for (uint8_t r = 0; r < VISIBLE_ROWS; ++r) {
        uint8_t idx = static_cast<uint8_t>(scrollTop_ + r);
        if (idx >= count) break;

        formatItem(idx, st, line, sizeof(line));
        int16_t yTop = 17 + static_cast<int16_t>(r * 15);

        if (idx == cursor_) {
            display.drawRBox(4, yTop, SCREEN_WIDTH - 14, 14, 3);
            display.setDrawColor(0);
            display.drawStr(8, yTop + 10, ">");
            display.drawStr(16, yTop + 10, line);
            display.setDrawColor(1);
        } else {
            display.drawStr(16, yTop + 10, line);
        }
    }

    // Minimal scrollbar
    constexpr int16_t SB_TOP = 18;
    constexpr int16_t SB_H   = 42;
    display.drawLine(123, SB_TOP, 123, SB_TOP + SB_H);
    if (count > 1) {
        int16_t thumbY = SB_TOP + static_cast<int16_t>((cursor_ * (SB_H - 8)) / (count - 1));
        display.drawBox(121, thumbY, 5, 8);
    }

    display.sendBuffer();
}
