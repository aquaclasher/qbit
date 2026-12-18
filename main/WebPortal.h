#pragma once
#include "BatteryMonitor.h"
#include "ClockWeather.h"
#include "Config.h"
#include "EmotionEngine.h"
#include "EyeRenderer.h"
#include "InputProvider.h"
#include "MiniGames.h"

#ifdef TARGET_ESP32_C3
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>

class WebPortal {
public:
    WebPortal(EmotionEngine& engine,
              EyeRenderer& renderer,
              InputProvider& inputs,
              MiniGames& games,
              ClockWeather& clockWeather,
              BatteryMonitor& battery);

    void begin();
    void update(uint32_t nowMs);

    void setWifiEnabled(bool enabled, bool savePref = true);
    bool isWifiEnabled() const { return wifiEnabled_; }

    const char* getBotName() const { return botName_; }
    const char* getUserName() const { return userName_; }

    uint8_t getContrast() const { return contrast_; }
    bool isFlipped() const { return flip_; }
    void setContrastAndSave(uint8_t c);
    void setFlipAndSave(bool flipped);
    void setImuModeAndSave(ImuMode mode);
    bool calibrateAndSaveImu();

private:
    EmotionEngine& engine_;
    EyeRenderer&   renderer_;
    InputProvider& inputs_;
    MiniGames&      games_;
    ClockWeather&   clockWeather_;
    BatteryMonitor& battery_;

    WebServer   server_;
    WiFiUDP     streamUdp_;
    Preferences prefs_;

    uint8_t  contrast_;
    bool     flip_;
    bool     wifiLowPwr_;
    bool     wifiEnabled_;
    bool     highPerfWifi_;
    bool     routesReady_;
    bool     isApMode_;
    uint32_t lastClientActiveMs_;
    uint32_t rebootAtMs_;
    char     botName_[16];
    char     userName_[16];

    // Web OTA state
    size_t   otaTotalSize_;
    size_t   otaWritten_;
    uint8_t  otaLastPct_;
    bool     otaFailed_;

    static constexpr uint8_t MAX_WIFI_SLOTS = 5;

    static void sanitizeName(const String& in, char* out, size_t maxLen);
    void migrateLegacyWifi();
    bool addOrUpdateWifiSlot(const String& ssid, const String& pass);
    bool deleteWifiSlot(uint8_t idx);
    void startWifiStack();
    void stopWifiStack();
    void setupRoutes();
    void setupArduinoOta();
    void markClientActive(uint32_t nowMs);
    void pollUdpStream(uint32_t nowMs);

    void handleManifest();
    void handleIcon();
    void handleIconPng();
    void handleServiceWorker();
    void handleStatus();
    void handleEmotion();
    void handleGaze();
    void handleAction();
    void handleBanner();
    void handleMacro();
    void handlePomodoro();
    void handleGame();
    void handleBitmap();
    void handleClock();
    void handleIdentity();
    void handleCalibrate();
    void handleSettings();
    void handleWifiSave();
    void handleWifiReset();
    void handleWifiList();
    void handleWifiAdd();
    void handleWifiDelete();
    void handleOtaComplete();
    void handleOtaUpload();
};
#endif
