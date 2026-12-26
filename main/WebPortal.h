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
#include <PubSubClient.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>

class WebPortal {
public:
    WebPortal(EmotionEngine& engine,
              EyeRenderer& renderer,
              InputProvider& inputs,
              MiniGames& games,
              ClockWeather& clockWeather,
              BatteryMonitor& battery);

    void begin(bool deferWifiForIntro = false);
    void update(uint32_t nowMs);

    void setWifiEnabled(bool enabled, bool savePref = true, bool silentScreen = false);
    bool isWifiEnabled() const { return wifiEnabled_; }
    bool isApMode() const { return isApMode_; }

    const char* getBotName() const { return botName_; }
    const char* getUserName() const { return userName_; }

    uint8_t getContrast() const { return contrast_; }
    bool isFlipped() const { return flip_; }
    void setContrastAndSave(uint8_t c);
    void setFlipAndSave(bool flipped);
    void setImuModeAndSave(ImuMode mode);
    bool calibrateAndSaveImu();
    bool calibrateBatteryAndSave(uint16_t targetMv);
    void setTutorialCallback(void (*cb)(bool armOnly)) { tutorialCb_ = cb; }

private:
    struct ArgView;

    EmotionEngine& engine_;
    EyeRenderer&   renderer_;
    InputProvider& inputs_;
    MiniGames&      games_;
    ClockWeather&   clockWeather_;
    BatteryMonitor& battery_;

    WebServer        server_;
    WiFiUDP          streamUdp_;
    Preferences      prefs_;
    WiFiClientSecure tlsClient_;
    PubSubClient     mqttClient_;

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
    bool     otaActive_;

    // Any-Network Cloud Access (HiveMQ Cloud MQTT over TLS)
    bool     cloudEnabled_;
    bool     cloudStatusDirty_;
    char     cloudHost_[96];
    uint16_t cloudPort_;
    char     cloudUser_[64];
    char     cloudPass_[64];
    char     deviceId_[28];
    char     claimCode_[16];
    char     topicCmd_[48];
    char     topicStatus_[48];
    char     topicOnline_[48];
    char     topicProvision_[56];
    bool     awaitProvision_;
    bool     pendingClearProvisionRetain_;
    bool     connectedAsBootstrap_;
    uint32_t lastCloudStatusMs_;
    uint32_t nextCloudRetryMs_;
    uint32_t cloudRetryDelayMs_;
    void     (*tutorialCb_)(bool armOnly);

    static constexpr uint8_t MAX_WIFI_SLOTS = 5;

    static void sanitizeName(const String& in, char* out, size_t maxLen);
    static void sanitizeToken(const String& in, char* out, size_t maxLen);
    void migrateLegacyWifi();
    bool addOrUpdateWifiSlot(const String& ssid, const String& pass);
    bool deleteWifiSlot(uint8_t idx);
    void startWifiStack(bool silentScreen = false);
    void stopWifiStack(bool silentScreen = false);
    void setupRoutes();
    void setupArduinoOta();
    void markClientActive(uint32_t nowMs);
    void pollUdpStream(uint32_t nowMs);

    void initCloudConfig();
    void computeClaimCode();
    void rebuildCloudTopics();
    void updateCloud(uint32_t nowMs);
    void publishCloudStatus(uint32_t nowMs);
    void handleCloudMessage(char* topic, uint8_t* payload, unsigned int length);

    void buildStatusJson(char* out, size_t outSize);
    void executeCommand(const char* cmd, const ArgView& args, int& httpCode, const char*& replyMsg);
    void handleHttpCmd(const char* cmd);

    void handleManifest();
    void handleIcon();
    void handleIconPng();
    void handleServiceWorker();
    void handleStatus();
    void handleCloudGet();
    void handleCloudSave();
    void handleCloudReset();
    void handleProvisionInfo();
    void handleWifiSave();
    void handleWifiReset();
    void handleWifiList();
    void handleWifiScan();
    void handleWifiAdd();
    void handleWifiDelete();
    void handleOtaComplete();
    void handleOtaUpload();
};
#endif
