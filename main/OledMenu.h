#pragma once
#include <stdint.h>
#include <U8g2lib.h>
#include "Config.h"
#include "Types.h"

struct MenuStateView {
    const char* botName;
    bool        living;
    bool        autoDemo;
    uint8_t     imuMode;
    bool        wifiOn;
    uint8_t     contrast;
    bool        flipped;
    bool        battPresent;
    uint8_t     battPct;
    uint16_t    battMv;
    const char* battState;
};

class OledMenu {
public:
    enum class MenuPage : uint8_t {
        MAIN    = 0,
        GAMES   = 1,
        BATTERY = 2
    };

    static constexpr uint8_t MAIN_COUNT  = 12;
    static constexpr uint8_t GAMES_COUNT = 7;

    OledMenu();

    void open(uint32_t nowMs);
    void openGames(uint32_t nowMs);
    void openBattery(uint32_t nowMs);
    void close();
    bool isOpen() const { return open_; }
    MenuPage getPage() const { return page_; }

    void nextItem(uint32_t nowMs);
    void prevItem(uint32_t nowMs);
    uint8_t getCursor() const { return cursor_; }
    void touchActivity(uint32_t nowMs);

    void updateAndRender(U8G2& display, uint32_t nowMs, const MenuStateView& st);

private:
    bool     open_;
    MenuPage page_;
    uint8_t  cursor_;
    uint8_t  scrollTop_;
    uint32_t lastActivityMs_;

    uint8_t currentItemCount() const;
    void formatItem(uint8_t idx, const MenuStateView& st, char* buf, size_t len) const;
};
