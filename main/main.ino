#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

#include "Config.h"
#include "Types.h"
#include "EyeRenderer.h"
#include "EmotionEngine.h"
#include "InputProvider.h"
#include "MiniGames.h"
#include "OledMenu.h"
#include "TutorialEngine.h"

#ifdef TARGET_ESP32_C3
#include <WiFi.h>
#include <esp_system.h>
#include "BatteryMonitor.h"
#include "ClockWeather.h"
#include "WebPortal.h"
#endif

// Full framebuffer (_F_) + Hardware I2C @ 400kHz on GPIO 8 (SDA) / GPIO 9 (SCL)
static U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

static EyeRenderer   renderer(display);
static EmotionEngine engine;
static InputProvider inputs;
static MiniGames      games;
static OledMenu       menu;
static TutorialEngine tutorial;

#ifdef TARGET_ESP32_C3
static BatteryMonitor battery;
static ClockWeather   clockWeather;
static WebPortal      portal(engine, renderer, inputs, games, clockWeather, battery);
#endif

static uint32_t lastFrameMs = 0;
#ifdef TARGET_ESP32_C3
static BatteryState lastBattState = BatteryState::NOT_PRESENT;
static uint32_t     lastLowBattAlertMs = 0;
#endif

static void handleOpenMenu(uint32_t nowMs) {
    menu.open(nowMs);
}

static void handleOpenGames(uint32_t nowMs) {
    menu.openGames(nowMs);
}

static void handleMenuNext(uint32_t nowMs) {
    if (menu.getPage() == OledMenu::MenuPage::BATTERY) {
        menu.open(nowMs);
        return;
    }
    menu.nextItem(nowMs);
}

static void handleMenuPrev(uint32_t nowMs) {
    if (menu.getPage() == OledMenu::MenuPage::BATTERY) {
        menu.open(nowMs);
        return;
    }
    menu.prevItem(nowMs);
}

static void handleToggleWifi() {
#ifdef TARGET_ESP32_C3
    portal.setWifiEnabled(!portal.isWifiEnabled());
#endif
}

static void handleExitClock() {
#ifdef TARGET_ESP32_C3
    clockWeather.exit();
#endif
}

static void handleTutorialEnableWifi() {
#ifdef TARGET_ESP32_C3
    if (!portal.isWifiEnabled()) {
        portal.setWifiEnabled(true, true, true);
    }
#endif
}

static bool handleTutorialIsWifiOn() {
#ifdef TARGET_ESP32_C3
    return portal.isWifiEnabled();
#else
    return false;
#endif
}

static bool handleTutorialIsApMode() {
#ifdef TARGET_ESP32_C3
    return portal.isApMode();
#else
    return false;
#endif
}

static uint8_t handleTutorialApStations() {
#ifdef TARGET_ESP32_C3
    return static_cast<uint8_t>(WiFi.softAPgetStationNum());
#else
    return 0;
#endif
}

static void handleTriggerTutorial(bool armOnly) {
    menu.close();
    games.exitToFace();
#ifdef TARGET_ESP32_C3
    clockWeather.exit();
#endif
    if (armOnly) {
        tutorial.armFirstBoot();
        engine.showBannerText("FIRST BOOT ARMED", 2400);
    } else {
        const char* bn =
#ifdef TARGET_ESP32_C3
            portal.getBotName();
#else
            "QBIT";
#endif
        tutorial.start(millis(), bn);
    }
}

static void handleMenuSelect(uint32_t nowMs) {
    uint8_t item = menu.getCursor();
    menu.touchActivity(nowMs);

    if (menu.getPage() == OledMenu::MenuPage::BATTERY) {
        menu.open(nowMs);
        return;
    }

    if (menu.getPage() == OledMenu::MenuPage::GAMES) {
        switch (item) {
            case 0: // Mochi Jump
                menu.close();
                games.startJumpGame(nowMs);
                break;
            case 1: // Reaction Reflex
                menu.close();
                games.startReflexGame(nowMs);
                break;
            case 2: // Flappy Mochi
                menu.close();
                games.startFlappyGame(nowMs);
                break;
            case 3: // Tower Stacker
                menu.close();
                games.startStackerGame(nowMs);
                break;
            case 4: // Tilt Breakout
                menu.close();
                games.startBreakoutGame(nowMs);
                break;
            case 5: // Space Shooter
                menu.close();
                games.startSpaceGame(nowMs);
                break;
            default: // < Back
                menu.close();
                break;
        }
        return;
    }

    switch (item) {
        case 0: // Mode: Living -> Demo -> Still
            if (!engine.isAutoDemo() && engine.isLivingMode()) {
                engine.setLivingMode(false);
                engine.setAutoDemo(true);
            } else if (engine.isAutoDemo()) {
                engine.setAutoDemo(false);
                engine.setLivingMode(false);
            } else {
                engine.setAutoDemo(false);
                engine.setLivingMode(true);
            }
            break;

        case 1: // Next Mood
            menu.close();
            engine.setAutoDemo(false);
            engine.nextEmotion();
            break;

        case 2: // Feed
            menu.close();
            engine.triggerFeed();
            break;

        case 3: { // IMU Mode: Auto -> Desk -> Keychain
            uint8_t nextImu = (static_cast<uint8_t>(inputs.getImuMode()) + 1) % 3;
#ifdef TARGET_ESP32_C3
            portal.setImuModeAndSave(static_cast<ImuMode>(nextImu));
#else
            inputs.setImuMode(static_cast<ImuMode>(nextImu));
#endif
            break;
        }

        case 4: // Calibrate IMU
            menu.close();
#ifdef TARGET_ESP32_C3
            portal.calibrateAndSaveImu();
#endif
            break;

        case 5: // Games > sub-menu
            menu.openGames(nowMs);
            break;

        case 6: // Clock & Weather
            menu.close();
#ifdef TARGET_ESP32_C3
            if (portal.isWifiEnabled() && WiFi.status() == WL_CONNECTED) {
                games.exitToFace();
                clockWeather.enter(nowMs);
            } else {
                engine.showBannerText("NEED WIFI!", 2200);
            }
#else
            engine.showBannerText("ESP32 ONLY!", 2000);
#endif
            break;

        case 7: // Wi-Fi ON/OFF
#ifdef TARGET_ESP32_C3
            portal.setWifiEnabled(!portal.isWifiEnabled());
#endif
            break;

        case 8: { // Brightness: Low -> Med -> High
#ifdef TARGET_ESP32_C3
            uint8_t c = portal.getContrast();
            uint8_t nextC = (c <= 90) ? 160 : ((c <= 190) ? 255 : 70);
            portal.setContrastAndSave(nextC);
#endif
            break;
        }

        case 9: // Flip 180
#ifdef TARGET_ESP32_C3
            portal.setFlipAndSave(!portal.isFlipped());
#endif
            break;

        case 10: // Battery Info page
            menu.openBattery(nowMs);
            break;

        case 11: // Replay Intro
            menu.close();
            handleTriggerTutorial(false);
            break;

        default: // < Back
            menu.close();
            break;
    }
}

static const TouchCallbacks TOUCH_CB = {
    handleOpenMenu,
    handleOpenGames,
    handleMenuNext,
    handleMenuPrev,
    handleMenuSelect,
    handleToggleWifi,
    handleExitClock
};

void setup() {
#ifdef TARGET_ESP32_C3
    setCpuFrequencyMhz(CPU_FREQ_MHZ); // 80 MHz: saves battery while keeping 33 FPS & Wi-Fi crisp
#endif
    Serial.begin(SERIAL_BAUD);
    delay(300);
#ifdef TARGET_ESP32_C3
    Serial.printf("Boot reset reason: %d\n", static_cast<int>(esp_reset_reason()));
#endif

#ifdef TARGET_ESP32_C3
    // Lock ESP32 Wire pins to GPIO 8/9 BEFORE U8g2 calls Wire.begin() internally
    Wire.setPins(OLED_SDA_PIN, OLED_SCL_PIN);
    Wire.setTimeOut(15); // Keep loose breadboard I2C errors from stalling loop()
#endif

    display.setI2CAddress(OLED_I2C_ADDR << 1);
    display.setBusClock(I2C_CLOCK_HZ);
    display.begin();
    Wire.setClock(I2C_CLOCK_HZ);

#ifdef TARGET_ESP32_C3
    randomSeed(esp_random());
#else
    randomSeed(analogRead(A0));
#endif

    uint32_t now = millis();
    engine.begin(now);
    inputs.begin();
    games.begin();
#ifdef TARGET_ESP32_C3
    battery.begin();
    bool firstBoot = tutorial.isFirstBootPending();
    portal.begin(firstBoot);
    portal.setTutorialCallback(handleTriggerTutorial);
    tutorial.setWifiCallbacks(handleTutorialEnableWifi,
                              handleTutorialIsWifiOn,
                              handleTutorialIsApMode,
                              handleTutorialApStations);
    now = millis();
    if (firstBoot) {
        tutorial.start(now, portal.getBotName());
    }
#else
    tutorial.begin(now, "QBIT");
#endif
    lastFrameMs = now;

    // Initial render
    if (tutorial.isActive()) {
        tutorial.updateAndRender(renderer.getDisplay(), now);
    } else {
        renderer.render(engine.getRenderEyes(),
                        engine.getRenderMouth(),
                        engine.getEmotion(),
                        engine.getAnimPhaseMs(),
                        engine.getBannerText(),
                        engine.isWinkClosed(),
                        engine.getBannerElapsedMs(),
                        engine.getBannerRemainingMs(),
                        engine.isBannerOnRight());
    }
}

void loop() {
    uint32_t now = millis();

    bool clockOn = false;
#ifdef TARGET_ESP32_C3
    clockOn = clockWeather.isActive();
#endif

    // Poll touch sensor (GPIO 3), MPU-6050 (GPIO 8/9 @ 400kHz), Serial, and Web/OTA
    if (tutorial.isActive()) {
#ifdef TARGET_ESP32_C3
        bool raw = (digitalRead(PIN_TOUCH) == HIGH);
        bool pressed = TOUCH_ACTIVE_HIGH ? raw : !raw;
#else
        bool pressed = false;
#endif
        tutorial.updateTouch(pressed, now);
    } else {
        if (tutorial.consumeJustFinished()) {
#ifdef TARGET_ESP32_C3
            bool raw = (digitalRead(PIN_TOUCH) == HIGH);
            bool pressed = TOUCH_ACTIVE_HIGH ? raw : !raw;
#else
            bool pressed = false;
#endif
            inputs.resetTouchState(pressed);
            engine.playMacro(4); // Cheer!
        }
        inputs.update(engine, games, menu.isOpen(), clockOn, TOUCH_CB, now);
    }
#ifdef TARGET_ESP32_C3
    battery.update(now);
    BatteryState bState = battery.getState();
    if (!tutorial.isActive() && games.getMode() == AppMode::FACE && !menu.isOpen() && !clockOn) {
        if (bState == BatteryState::LOW_BATTERY &&
            (lastBattState != BatteryState::LOW_BATTERY ||
             static_cast<uint32_t>(now - lastLowBattAlertMs) >= 60000UL)) {
            lastLowBattAlertMs = now;
            engine.triggerBatteryAnim(BatteryState::LOW_BATTERY);
        } else if (bState == BatteryState::FULL && lastBattState != BatteryState::FULL) {
            engine.triggerBatteryAnim(BatteryState::FULL);
        }
    }
    lastBattState = bState;
    portal.update(now);
#endif

    // Fixed-interval ~33 FPS render tick
    if (now - lastFrameMs >= FRAME_INTERVAL_MS) {
        lastFrameMs = now;
        if (tutorial.isActive()) {
            tutorial.updateAndRender(renderer.getDisplay(), now);
        } else if (menu.isOpen()) {
            MenuStateView st{};
            st.living   = engine.isLivingMode();
            st.autoDemo = engine.isAutoDemo();
            st.imuMode  = static_cast<uint8_t>(inputs.getImuMode());
#ifdef TARGET_ESP32_C3
            st.botName     = portal.getBotName();
            st.wifiOn      = portal.isWifiEnabled();
            st.contrast    = portal.getContrast();
            st.flipped     = portal.isFlipped();
            st.battPresent = battery.isPresent();
            st.battPct     = battery.getPercent();
            st.battMv      = battery.getVoltageMv();
            st.battState   = battery.getStateLabel();
#else
            st.botName     = "MOCHI";
            st.wifiOn      = false;
            st.contrast    = 200;
            st.flipped     = false;
            st.battPresent = false;
            st.battPct     = 0;
            st.battMv      = 0;
            st.battState   = "Not Wired";
#endif
            menu.updateAndRender(renderer.getDisplay(), now, st);
        } else if (clockOn) {
#ifdef TARGET_ESP32_C3
            clockWeather.updateAndRender(renderer.getDisplay(), now);
#endif
        } else if (games.getMode() == AppMode::FACE) {
            engine.update(now);
            RenderExtras extras = engine.getRenderExtras();
            renderer.render(engine.getRenderEyes(),
                            engine.getRenderMouth(),
                            engine.getEmotion(),
                            engine.getAnimPhaseMs(),
                            engine.getBannerText(),
                            engine.isWinkClosed(),
                            engine.getBannerElapsedMs(),
                            engine.getBannerRemainingMs(),
                            engine.isBannerOnRight(),
                            &extras);
        } else {
            games.updateAndRender(renderer.getDisplay(), now);
        }
    }
}
