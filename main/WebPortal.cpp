#include "WebPortal.h"

#ifdef TARGET_ESP32_C3
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "IconPng.h"
#include "WebAppHtml.h"

namespace {
int8_t hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
} // namespace

void WebPortal::sanitizeName(const String& in, char* out, size_t maxLen) {
    size_t j = 0;
    for (size_t i = 0; i < in.length() && j + 1 < maxLen; ++i) {
        char c = in[i];
        if (c >= 32 && c <= 126 && c != '"' && c != '\\') {
            out[j++] = c;
        }
    }
    out[j] = '\0';
}

WebPortal::WebPortal(EmotionEngine& engine,
                     EyeRenderer& renderer,
                     InputProvider& inputs,
                     MiniGames& games,
                     ClockWeather& clockWeather,
                     BatteryMonitor& battery)
    : engine_(engine),
      renderer_(renderer),
      inputs_(inputs),
      games_(games),
      clockWeather_(clockWeather),
      battery_(battery),
      server_(80),
      contrast_(200),
      flip_(false),
      wifiLowPwr_(true),
      wifiEnabled_(true),
      highPerfWifi_(false),
      routesReady_(false),
      isApMode_(false),
      lastClientActiveMs_(0),
      rebootAtMs_(0),
      otaTotalSize_(0),
      otaWritten_(0),
      otaLastPct_(255),
      otaFailed_(false) {
    snprintf(botName_, sizeof(botName_), "MOCHI");
    userName_[0] = '\0';
}

void WebPortal::begin() {
    prefs_.begin("mochi", false);
    contrast_        = prefs_.getUChar("contrast", 200);
    flip_            = prefs_.getBool("flip", false);
    wifiLowPwr_      = prefs_.getBool("wifiLowPwr", true);
    wifiEnabled_     = prefs_.getBool("wifiOn", true);
    uint8_t touchMd    = prefs_.getUChar("touchMode", 0);
    uint8_t imuMd      = prefs_.getUChar("imuMode", 0);
    uint16_t demoMs    = prefs_.getUShort("demoMs", DEMO_CYCLE_MS);
    uint16_t hungryMin = prefs_.getUShort("hungryMin", 2);
    float bx           = prefs_.getFloat("mpuBx", 0.0f);
    float by         = prefs_.getFloat("mpuBy", 0.0f);
    float bz         = prefs_.getFloat("mpuBz", 0.0f);

    String bn = prefs_.getString("botName", "MOCHI");
    bn.trim();
    if (bn.length() == 0) bn = "MOCHI";
    sanitizeName(bn, botName_, sizeof(botName_));
    if (botName_[0] == '\0') snprintf(botName_, sizeof(botName_), "MOCHI");

    String un = prefs_.getString("userName", "");
    un.trim();
    sanitizeName(un, userName_, sizeof(userName_));

    if (touchMd > 2) touchMd = 0;
    if (imuMd > 2) imuMd = 0;
    inputs_.setTouchMode(static_cast<TouchActionMode>(touchMd));
    inputs_.setImuMode(static_cast<ImuMode>(imuMd));
    inputs_.setMpuBias(bx, by, bz);

    renderer_.setContrast(contrast_);
    renderer_.setFlip(flip_);
    engine_.setDemoIntervalMs(demoMs);
    engine_.setHungryIntervalMin(hungryMin);

    migrateLegacyWifi();

    setupRoutes();
    routesReady_ = true;

    if (wifiEnabled_) {
        startWifiStack();
    } else {
        WiFi.mode(WIFI_OFF);
        Serial.println(F("Wi-Fi OFF (triple-tap TTP223 or use Menu to enable)"));
    }

    // Boot greeting if owner name is configured
    if (userName_[0] != '\0') {
        char greet[BANNER_BUF_SIZE];
        snprintf(greet, sizeof(greet), "HI %s!", userName_);
        engine_.triggerReaction(EmotionID::HAPPY, 2600);
        engine_.showBannerText(greet, 3200);
    } else if (!wifiEnabled_) {
        engine_.showBannerText("WIFI OFF", 2000);
    }
}

void WebPortal::migrateLegacyWifi() {
    String oldSsid = prefs_.getString("ssid", "");
    oldSsid.trim();
    if (oldSsid.length() > 0) {
        addOrUpdateWifiSlot(oldSsid, prefs_.getString("pass", ""));
        prefs_.remove("ssid");
        prefs_.remove("pass");
    }
}

bool WebPortal::addOrUpdateWifiSlot(const String& ssidIn, const String& pass) {
    String ssid = ssidIn;
    ssid.trim();
    if (ssid.length() == 0) return false;

    int8_t emptyIdx = -1;
    for (uint8_t i = 0; i < MAX_WIFI_SLOTS; ++i) {
        char sk[6], pk[6];
        snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(i));
        snprintf(pk, sizeof(pk), "w%up", static_cast<unsigned>(i));
        String cur = prefs_.getString(sk, "");
        if (cur == ssid) {
            prefs_.putString(pk, pass);
            return true;
        }
        if (cur.length() == 0 && emptyIdx < 0) {
            emptyIdx = static_cast<int8_t>(i);
        }
    }

    uint8_t target = (emptyIdx >= 0) ? static_cast<uint8_t>(emptyIdx) : static_cast<uint8_t>(MAX_WIFI_SLOTS - 1);
    if (emptyIdx < 0) {
        for (uint8_t i = 0; i < MAX_WIFI_SLOTS - 1; ++i) {
            char sk0[6], pk0[6], sk1[6], pk1[6];
            snprintf(sk0, sizeof(sk0), "w%us", static_cast<unsigned>(i));
            snprintf(pk0, sizeof(pk0), "w%up", static_cast<unsigned>(i));
            snprintf(sk1, sizeof(sk1), "w%us", static_cast<unsigned>(i + 1));
            snprintf(pk1, sizeof(pk1), "w%up", static_cast<unsigned>(i + 1));
            prefs_.putString(sk0, prefs_.getString(sk1, ""));
            prefs_.putString(pk0, prefs_.getString(pk1, ""));
        }
    }
    char sk[6], pk[6];
    snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(target));
    snprintf(pk, sizeof(pk), "w%up", static_cast<unsigned>(target));
    prefs_.putString(sk, ssid);
    prefs_.putString(pk, pass);
    return true;
}

bool WebPortal::deleteWifiSlot(uint8_t idx) {
    if (idx >= MAX_WIFI_SLOTS) return false;
    for (uint8_t i = idx; i < MAX_WIFI_SLOTS - 1; ++i) {
        char sk0[6], pk0[6], sk1[6], pk1[6];
        snprintf(sk0, sizeof(sk0), "w%us", static_cast<unsigned>(i));
        snprintf(pk0, sizeof(pk0), "w%up", static_cast<unsigned>(i));
        snprintf(sk1, sizeof(sk1), "w%us", static_cast<unsigned>(i + 1));
        snprintf(pk1, sizeof(pk1), "w%up", static_cast<unsigned>(i + 1));
        String nextS = prefs_.getString(sk1, "");
        String nextP = prefs_.getString(pk1, "");
        if (nextS.length() > 0) {
            prefs_.putString(sk0, nextS);
            prefs_.putString(pk0, nextP);
        } else {
            prefs_.remove(sk0);
            prefs_.remove(pk0);
        }
    }
    char lastS[6], lastP[6];
    snprintf(lastS, sizeof(lastS), "w%us", static_cast<unsigned>(MAX_WIFI_SLOTS - 1));
    snprintf(lastP, sizeof(lastP), "w%up", static_cast<unsigned>(MAX_WIFI_SLOTS - 1));
    prefs_.remove(lastS);
    prefs_.remove(lastP);
    return true;
}

void WebPortal::startWifiStack() {
    battery_.notifyLoadChange(millis());

    String ssids[MAX_WIFI_SLOTS];
    String passes[MAX_WIFI_SLOTS];
    uint8_t slotCount = 0;
    for (uint8_t i = 0; i < MAX_WIFI_SLOTS; ++i) {
        char sk[6], pk[6];
        snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(i));
        snprintf(pk, sizeof(pk), "w%up", static_cast<unsigned>(i));
        String s = prefs_.getString(sk, "");
        s.trim();
        if (s.length() > 0) {
            ssids[slotCount]  = s;
            passes[slotCount] = prefs_.getString(pk, "");
            ++slotCount;
        }
    }

    bool connected = false;
    if (slotCount > 0) {
        engine_.showBannerText("WIFI...", WIFI_CONNECT_TIMEOUT_MS);
        renderer_.render(engine_.getRenderEyes(),
                         engine_.getRenderMouth(),
                         engine_.getEmotion(),
                         engine_.getAnimPhaseMs(),
                         engine_.getBannerText(),
                         engine_.isWinkClosed());

        WiFi.mode(WIFI_STA);
        WiFi.setSleep(true); // Power-save modem sleep until WebApp / APK is active
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        WiFi.setHostname(MDNS_HOSTNAME);

        uint8_t chosenIdx = 0;
        if (slotCount > 1) {
            int nFound   = WiFi.scanNetworks(false, false);
            int bestRssi = -999;
            for (int n = 0; n < nFound; ++n) {
                String cand = WiFi.SSID(n);
                int rssi = WiFi.RSSI(n);
                for (uint8_t s = 0; s < slotCount; ++s) {
                    if (cand == ssids[s] && rssi > bestRssi) {
                        bestRssi  = rssi;
                        chosenIdx = s;
                    }
                }
            }
            WiFi.scanDelete();
        }

        Serial.print(F("Connecting to Wi-Fi: "));
        Serial.println(ssids[chosenIdx]);
        WiFi.begin(ssids[chosenIdx].c_str(), passes[chosenIdx].c_str());

        uint32_t startMs = millis();
        while (WiFi.status() != WL_CONNECTED &&
               (millis() - startMs < WIFI_CONNECT_TIMEOUT_MS)) {
            delay(150);
        }
        connected = (WiFi.status() == WL_CONNECTED);
    }

    if (connected) {
        isApMode_ = false;
        Serial.print(F("Wi-Fi connected! IP: "));
        Serial.println(WiFi.localIP());
    } else {
        isApMode_ = true;
        WiFi.mode(WIFI_AP);
        WiFi.setSleep(false);
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        WiFi.softAP(AP_SSID, AP_PASS);
        Serial.print(F("Started SoftAP: "));
        Serial.print(AP_SSID);
        Serial.print(F(" (pass: "));
        Serial.print(AP_PASS);
        Serial.print(F(") IP: "));
        Serial.println(WiFi.softAPIP());
    }

    if (MDNS.begin(MDNS_HOSTNAME)) {
        MDNS.addService("http", "tcp", 80);
        Serial.print(F("mDNS active: http://"));
        Serial.print(MDNS_HOSTNAME);
        Serial.println(F(".local"));
    }

    server_.begin();
    streamUdp_.begin(STREAM_UDP_PORT);
    setupArduinoOta();

    if (isApMode_) {
        engine_.showBannerText("AP:192.168.4.1", 3500);
    } else {
        engine_.showBannerText("mochi.local", 3500);
    }
}

void WebPortal::stopWifiStack() {
    battery_.notifyLoadChange(millis());
    highPerfWifi_       = false;
    lastClientActiveMs_ = 0;
    clockWeather_.exit();
    streamUdp_.stop();
    server_.stop();
    ArduinoOTA.end();
    MDNS.end();
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_OFF);
    Serial.println(F("Wi-Fi OFF"));
    engine_.showBannerText("WIFI OFF", 2000);
}

void WebPortal::setWifiEnabled(bool enabled, bool savePref) {
    if (wifiEnabled_ == enabled) return;
    wifiEnabled_ = enabled;
    if (savePref) {
        prefs_.putBool("wifiOn", wifiEnabled_);
    }
    if (wifiEnabled_) {
        startWifiStack();
    } else {
        stopWifiStack();
    }
}

void WebPortal::setContrastAndSave(uint8_t c) {
    contrast_ = c;
    renderer_.setContrast(contrast_);
    prefs_.putUChar("contrast", contrast_);
}

void WebPortal::setFlipAndSave(bool flipped) {
    flip_ = flipped;
    renderer_.setFlip(flip_);
    prefs_.putBool("flip", flip_);
}

void WebPortal::setImuModeAndSave(ImuMode mode) {
    inputs_.setImuMode(mode);
    prefs_.putUChar("imuMode", static_cast<uint8_t>(mode));
}

bool WebPortal::calibrateAndSaveImu() {
    float bx = 0.0f, by = 0.0f, bz = 0.0f;
    if (!inputs_.calibrateMPU(bx, by, bz)) {
        engine_.showBannerText("NO IMU!", 2000);
        return false;
    }
    prefs_.putFloat("mpuBx", bx);
    prefs_.putFloat("mpuBy", by);
    prefs_.putFloat("mpuBz", bz);
    engine_.showBannerText("CAL OK!", 2000);
    return true;
}

void WebPortal::markClientActive(uint32_t nowMs) {
    lastClientActiveMs_ = nowMs;
    if (!isApMode_ && wifiEnabled_ && !highPerfWifi_) {
        WiFi.setSleep(false);
        highPerfWifi_ = true;
        battery_.notifyLoadChange(nowMs);
    }
}

void WebPortal::update(uint32_t nowMs) {
    if (wifiEnabled_) {
        server_.handleClient();
        ArduinoOTA.handle();
        pollUdpStream(nowMs);

        if (!isApMode_ && highPerfWifi_ &&
            static_cast<uint32_t>(nowMs - lastClientActiveMs_) >= 15000UL) {
            WiFi.setSleep(true);
            highPerfWifi_ = false;
            battery_.notifyLoadChange(nowMs);
        }
    }

    if (rebootAtMs_ != 0 && static_cast<int32_t>(nowMs - rebootAtMs_) >= 0) {
        delay(50);
        ESP.restart();
    }
}

void WebPortal::pollUdpStream(uint32_t nowMs) {
    uint8_t pkt[1030];
    for (uint8_t i = 0; i < 16; ++i) {
        int packetSize = streamUdp_.parsePacket();
        if (packetSize <= 0) break;

        int n = streamUdp_.read(pkt, sizeof(pkt));
        // Flush any trailing bytes from oversized packets
        while (streamUdp_.available() > 0) {
            streamUdp_.read();
        }

        if (n == 1030 &&
            pkt[0] == 'M' && pkt[1] == 'C' && pkt[2] == 'H' && pkt[3] == 'V') {
            markClientActive(nowMs);
            clockWeather_.exit();
            games_.pushStreamFrame(pkt + 6, pkt[4], pkt[5], nowMs);
        } else if (n == 1028 &&
                   pkt[0] == 'M' && pkt[1] == 'C' && pkt[2] == 'H' && pkt[3] == 'F') {
            markClientActive(nowMs);
            clockWeather_.exit();
            games_.setStreamFrame(pkt + 4, nowMs);
        } else if (n == 7 &&
                   pkt[0] == 'M' && pkt[1] == 'C' && pkt[2] == 'H' && pkt[3] == 'G') {
            markClientActive(nowMs);
            engine_.notifyInteraction();
            int8_t  rawX  = static_cast<int8_t>(pkt[4]);
            int8_t  rawY  = static_cast<int8_t>(pkt[5]);
            uint8_t flags = pkt[6];
            if (flags & 0x02U) {
                engine_.clearGaze();
                games_.setExternalTilt(0.0f, 0.0f, nowMs);
            } else {
                float fx = static_cast<float>(rawX) / 100.0f;
                float fy = static_cast<float>(rawY) / 100.0f;
                if (games_.needsTilt()) {
                    games_.setExternalTilt(fx, fy, nowMs);
                } else {
                    engine_.setGaze(fx, fy);
                }
            }
            if (flags & 0x01U) {
                if (games_.getMode() != AppMode::FACE && games_.getMode() != AppMode::BITMAP) {
                    games_.onTap(nowMs);
                } else {
                    engine_.triggerTap();
                }
            }
        } else if (n >= 4 &&
                   pkt[0] == 'M' && pkt[1] == 'C' && pkt[2] == 'H' && pkt[3] == 'S') {
            markClientActive(nowMs);
            games_.exitToFace();
        }
    }
}

void WebPortal::setupRoutes() {
    if (routesReady_) return;
    server_.on("/", HTTP_GET, [this]() {
        markClientActive(millis());
        server_.send_P(200, "text/html", WEB_APP_HTML);
    });
    server_.on("/manifest.json", HTTP_GET, [this]() { handleManifest(); });
    server_.on("/icon.svg", HTTP_GET, [this]() { handleIcon(); });
    server_.on("/icon-192.png", HTTP_GET, [this]() { handleIconPng(); });
    server_.on("/sw.js", HTTP_GET, [this]() { handleServiceWorker(); });
    server_.on("/api/status", HTTP_GET, [this]() { markClientActive(millis()); handleStatus(); });
    server_.on("/api/emotion", HTTP_POST, [this]() { markClientActive(millis()); handleEmotion(); });
    server_.on("/api/gaze", HTTP_POST, [this]() { markClientActive(millis()); handleGaze(); });
    server_.on("/api/action", HTTP_POST, [this]() { markClientActive(millis()); handleAction(); });
    server_.on("/api/banner", HTTP_POST, [this]() { markClientActive(millis()); handleBanner(); });
    server_.on("/api/macro", HTTP_POST, [this]() { markClientActive(millis()); handleMacro(); });
    server_.on("/api/pomodoro", HTTP_POST, [this]() { markClientActive(millis()); handlePomodoro(); });
    server_.on("/api/game", HTTP_POST, [this]() { markClientActive(millis()); handleGame(); });
    server_.on("/api/bitmap", HTTP_POST, [this]() { markClientActive(millis()); handleBitmap(); });
    server_.on("/api/clock", HTTP_POST, [this]() { markClientActive(millis()); handleClock(); });
    server_.on("/api/identity", HTTP_POST, [this]() { markClientActive(millis()); handleIdentity(); });
    server_.on("/api/calibrate", HTTP_POST, [this]() { markClientActive(millis()); handleCalibrate(); });
    server_.on("/api/settings", HTTP_POST, [this]() { markClientActive(millis()); handleSettings(); });
    server_.on("/api/wifi", HTTP_POST, [this]() { markClientActive(millis()); handleWifiSave(); });
    server_.on("/api/wifi/reset", HTTP_POST, [this]() { markClientActive(millis()); handleWifiReset(); });
    server_.on("/api/wifi/list", HTTP_GET, [this]() { markClientActive(millis()); handleWifiList(); });
    server_.on("/api/wifi/add", HTTP_POST, [this]() { markClientActive(millis()); handleWifiAdd(); });
    server_.on("/api/wifi/delete", HTTP_POST, [this]() { markClientActive(millis()); handleWifiDelete(); });
    server_.on(
        "/api/ota",
        HTTP_POST,
        [this]() { markClientActive(millis()); handleOtaComplete(); },
        [this]() { markClientActive(millis()); handleOtaUpload(); }
    );
}

void WebPortal::setupArduinoOta() {
    ArduinoOTA.setHostname(MDNS_HOSTNAME);

    ArduinoOTA.onStart([this]() {
        markClientActive(millis());
        otaLastPct_ = 255;
        renderer_.renderOtaProgress(0, "IDE OTA");
    });

    ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
        if (total == 0) return;
        uint8_t pct = static_cast<uint8_t>((progress * 100UL) / total);
        if (otaLastPct_ == 255 || pct >= otaLastPct_ + 5 || pct == 100) {
            otaLastPct_ = pct;
            renderer_.renderOtaProgress(pct, "IDE OTA");
        }
    });

    ArduinoOTA.onEnd([this]() {
        renderer_.renderOtaProgress(100, "REBOOTING");
    });

    ArduinoOTA.onError([this](ota_error_t error) {
        (void)error;
        engine_.showBannerText("OTA ERROR!", 2500);
    });

    ArduinoOTA.begin();
}

void WebPortal::handleManifest() {
    static const char MANIFEST[] PROGMEM =
        "{\"id\":\"/\",\"name\":\"MochiBot Studio\",\"short_name\":\"MochiBot\","
        "\"start_url\":\"/\",\"scope\":\"/\",\"display\":\"standalone\","
        "\"background_color\":\"#0b0f19\",\"theme_color\":\"#0b0f19\","
        "\"icons\":["
        "{\"src\":\"/icon-192.png\",\"sizes\":\"192x192\",\"type\":\"image/png\",\"purpose\":\"any maskable\"},"
        "{\"src\":\"/icon.svg\",\"sizes\":\"any\",\"type\":\"image/svg+xml\"}"
        "]}";
    server_.send_P(200, "application/manifest+json", MANIFEST);
}

void WebPortal::handleIcon() {
    static const char ICON_SVG[] PROGMEM =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 128 128'>"
        "<rect width='128' height='128' rx='28' fill='#0b0f19'/>"
        "<rect x='24' y='34' width='26' height='36' rx='11' fill='#38bdf8'/>"
        "<rect x='78' y='34' width='26' height='36' rx='11' fill='#38bdf8'/>"
        "<rect x='50' y='84' width='28' height='10' rx='5' fill='#a855f7'/>"
        "</svg>";
    server_.send_P(200, "image/svg+xml", ICON_SVG);
}

void WebPortal::handleIconPng() {
    server_.send_P(
        200,
        "image/png",
        reinterpret_cast<const char*>(ICON_192_PNG),
        sizeof(ICON_192_PNG)
    );
}

void WebPortal::handleServiceWorker() {
    static const char SW_JS[] PROGMEM =
        "self.addEventListener('install',e=>self.skipWaiting());"
        "self.addEventListener('activate',e=>e.waitUntil(self.clients.claim()));"
        "self.addEventListener('fetch',e=>{e.respondWith(fetch(e.request));});";
    server_.sendHeader("Cache-Control", "no-cache");
    server_.send_P(200, "application/javascript", SW_JS);
}

void WebPortal::handleStatus() {
    IPAddress ip   = isApMode_ ? WiFi.softAPIP() : WiFi.localIP();
    int       rssi = isApMode_ ? 0 : WiFi.RSSI();
    char      ipStr[20];
    snprintf(ipStr, sizeof(ipStr), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);

    char json[880];
    snprintf(
        json,
        sizeof(json),
        "{\"emotion\":%u,\"autoDemo\":%s,\"living\":%s,\"demoMs\":%u,\"hungryMin\":%u,\"contrast\":%u,\"flip\":%s,"
        "\"wifiLowPwr\":%s,\"wifiOn\":%s,\"touchMode\":%u,\"imuMode\":%u,\"deskActive\":%s,"
        "\"clockActive\":%s,\"botName\":\"%s\",\"userName\":\"%s\","
        "\"modeId\":%u,\"bestJump\":%u,\"bestReflex\":%u,\"bestFlappy\":%u,"
        "\"bestStack\":%u,\"bestBreakout\":%u,\"bestSpace\":%u,"
        "\"battPresent\":%s,\"battMv\":%u,\"battPct\":%u,\"battState\":\"%s\","
        "\"udpPort\":%u,\"udpRx\":%lu,\"udpLost\":%lu,\"udpBuf\":%u,\"udpBufCap\":%u,"
        "\"pomodoroActive\":%s,\"pomodoroSec\":%lu,\"imu\":%s,\"mode\":\"%s\","
        "\"ip\":\"%s\",\"rssi\":%d,\"cpuMhz\":%u,\"heap\":%lu,\"uptime\":%lu,\"fw\":\"%s\"}",
        static_cast<unsigned>(engine_.getEmotion()),
        engine_.isAutoDemo() ? "true" : "false",
        engine_.isLivingMode() ? "true" : "false",
        static_cast<unsigned>(engine_.getDemoIntervalMs()),
        static_cast<unsigned>(engine_.getHungryIntervalMin()),
        static_cast<unsigned>(contrast_),
        flip_ ? "true" : "false",
        wifiLowPwr_ ? "true" : "false",
        wifiEnabled_ ? "true" : "false",
        static_cast<unsigned>(inputs_.getTouchMode()),
        static_cast<unsigned>(inputs_.getImuMode()),
        inputs_.isDeskModeActive() ? "true" : "false",
        clockWeather_.isActive() ? "true" : "false",
        botName_,
        userName_,
        static_cast<unsigned>(games_.getMode()),
        static_cast<unsigned>(games_.getBestJumpScore()),
        static_cast<unsigned>(games_.getBestReflexMs()),
        static_cast<unsigned>(games_.getBestFlappyScore()),
        static_cast<unsigned>(games_.getBestStackScore()),
        static_cast<unsigned>(games_.getBestBreakoutScore()),
        static_cast<unsigned>(games_.getBestSpaceScore()),
        battery_.isPresent() ? "true" : "false",
        static_cast<unsigned>(battery_.getVoltageMv()),
        static_cast<unsigned>(battery_.getPercent()),
        battery_.getStateLabel(),
        static_cast<unsigned>(STREAM_UDP_PORT),
        static_cast<unsigned long>(games_.getStreamRxCount()),
        static_cast<unsigned long>(games_.getStreamLostCount()),
        static_cast<unsigned>(games_.getStreamBufCount()),
        static_cast<unsigned>(games_.getStreamBufCap()),
        engine_.isPomodoroActive() ? "true" : "false",
        static_cast<unsigned long>(engine_.getPomodoroRemainingSec()),
        inputs_.isMpuPresent() ? "true" : "false",
        isApMode_ ? "AP" : "STA",
        ipStr,
        rssi,
        static_cast<unsigned>(getCpuFrequencyMhz()),
        static_cast<unsigned long>(ESP.getFreeHeap()),
        static_cast<unsigned long>(millis() / 1000UL),
        FIRMWARE_VERSION
    );

    server_.send(200, "application/json", json);
}

void WebPortal::handleEmotion() {
    if (!server_.hasArg("id")) {
        server_.send(400, "text/plain", "missing id");
        return;
    }
    int id = server_.arg("id").toInt();
    if (id < 0 || id >= static_cast<int>(EmotionID::COUNT)) {
        id = 0;
    }
    clockWeather_.exit();
    games_.exitToFace();
    engine_.notifyInteraction();
    engine_.setAutoDemo(false);
    engine_.setEmotion(static_cast<EmotionID>(id));
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleGaze() {
    engine_.notifyInteraction();
    if (server_.hasArg("center") && server_.arg("center") == "1") {
        engine_.clearGaze();
        games_.setExternalTilt(0.0f, 0.0f, millis());
        server_.send(200, "text/plain", "ok");
        return;
    }
    float x = server_.hasArg("x") ? server_.arg("x").toFloat() : 0.0f;
    float y = server_.hasArg("y") ? server_.arg("y").toFloat() : 0.0f;
    if (games_.needsTilt()) {
        games_.setExternalTilt(x, y, millis());
    } else {
        engine_.setGaze(x, y);
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleAction() {
    engine_.notifyInteraction();
    String type = server_.arg("type");
    if (type == "blink") {
        engine_.triggerBlink();
    } else if (type == "tap") {
        engine_.triggerTap();
    } else if (type == "shake") {
        engine_.triggerShake();
    } else if (type == "feed") {
        clockWeather_.exit();
        games_.exitToFace();
        engine_.triggerFeed();
    } else if (type == "next") {
        clockWeather_.exit();
        games_.exitToFace();
        engine_.setAutoDemo(false);
        engine_.nextEmotion();
    } else if (type == "autodemo") {
        clockWeather_.exit();
        games_.exitToFace();
        engine_.setAutoDemo(!engine_.isAutoDemo());
    } else if (type == "living") {
        engine_.setLivingMode(!engine_.isLivingMode());
        if (engine_.isLivingMode()) {
            engine_.setAutoDemo(false);
        }
    } else {
        server_.send(400, "text/plain", "unknown action");
        return;
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleBanner() {
    engine_.notifyInteraction();
    String   msg       = server_.arg("msg");
    uint16_t ms        = server_.hasArg("ms") ? static_cast<uint16_t>(server_.arg("ms").toInt()) : 3000;
    bool     dockRight = server_.hasArg("right") && (server_.arg("right").toInt() != 0);
    if (ms < 500) ms = 500;
    clockWeather_.exit();
    games_.exitToFace();
    engine_.showBannerText(msg.c_str(), ms, dockRight);
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleMacro() {
    engine_.notifyInteraction();
    int id = server_.hasArg("id") ? server_.arg("id").toInt() : 0;
    if (id < 0 || id > 3) id = 0;
    clockWeather_.exit();
    games_.exitToFace();
    engine_.playMacro(static_cast<uint8_t>(id));
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handlePomodoro() {
    int mins = server_.hasArg("min") ? server_.arg("min").toInt() : 0;
    clockWeather_.exit();
    games_.exitToFace();
    if (mins <= 0) {
        engine_.stopPomodoro();
    } else {
        engine_.startPomodoro(static_cast<uint16_t>(mins));
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleGame() {
    String mode = server_.arg("mode");
    uint32_t now = millis();
    clockWeather_.exit();
    if (mode == "face") {
        games_.exitToFace();
    } else if (mode == "jump") {
        games_.startJumpGame(now);
    } else if (mode == "reflex") {
        games_.startReflexGame(now);
    } else if (mode == "flappy") {
        games_.startFlappyGame(now);
    } else if (mode == "stacker") {
        games_.startStackerGame(now);
    } else if (mode == "breakout") {
        games_.startBreakoutGame(now);
    } else if (mode == "space") {
        games_.startSpaceGame(now);
    } else if (mode == "tilt") {
        float x = server_.hasArg("x") ? server_.arg("x").toFloat() : 0.0f;
        float y = server_.hasArg("y") ? server_.arg("y").toFloat() : 0.0f;
        games_.setExternalTilt(x, y, now);
    } else if (mode == "tap") {
        games_.onTap(now);
    } else {
        server_.send(400, "text/plain", "unknown game mode");
        return;
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleBitmap() {
    clockWeather_.exit();
    if (server_.hasArg("clear") && server_.arg("clear") == "1") {
        games_.exitToFace();
        server_.send(200, "text/plain", "ok");
        return;
    }
    if (!server_.hasArg("hex")) {
        server_.send(400, "text/plain", "missing hex");
        return;
    }
    const String& hex = server_.arg("hex");
    if (hex.length() < 2048) {
        server_.send(400, "text/plain", "expected 2048 hex chars");
        return;
    }

    uint8_t buf[1024];
    for (size_t i = 0; i < 1024; ++i) {
        int8_t hi = hexVal(hex[i * 2]);
        int8_t lo = hexVal(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            server_.send(400, "text/plain", "invalid hex");
            return;
        }
        buf[i] = static_cast<uint8_t>((hi << 4) | lo);
    }

    games_.setCustomBitmap(buf);
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleClock() {
    bool open = server_.hasArg("open") ? (server_.arg("open").toInt() != 0) : !clockWeather_.isActive();
    if (open) {
        if (WiFi.status() != WL_CONNECTED) {
            server_.send(400, "text/plain", "connect to home Wi-Fi first");
            return;
        }
        games_.exitToFace();
        clockWeather_.enter(millis());
    } else {
        clockWeather_.exit();
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleIdentity() {
    String bn = server_.hasArg("botName") ? server_.arg("botName") : String(botName_);
    String un = server_.hasArg("userName") ? server_.arg("userName") : String(userName_);
    bn.trim();
    un.trim();
    if (bn.length() == 0) bn = "MOCHI";

    sanitizeName(bn, botName_, sizeof(botName_));
    if (botName_[0] == '\0') snprintf(botName_, sizeof(botName_), "MOCHI");
    sanitizeName(un, userName_, sizeof(userName_));

    prefs_.putString("botName", botName_);
    prefs_.putString("userName", userName_);

    if (userName_[0] != '\0') {
        char greet[BANNER_BUF_SIZE];
        snprintf(greet, sizeof(greet), "HI %s!", userName_);
        engine_.showBannerText(greet, 2500);
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleCalibrate() {
    if (calibrateAndSaveImu()) {
        server_.send(200, "text/plain", "ok");
    } else {
        server_.send(400, "text/plain", "imu not detected");
    }
}

void WebPortal::handleSettings() {
    if (server_.hasArg("contrast")) {
        int c = server_.arg("contrast").toInt();
        if (c < 0) c = 0;
        if (c > 255) c = 255;
        setContrastAndSave(static_cast<uint8_t>(c));
    }
    if (server_.hasArg("flip")) {
        setFlipAndSave(server_.arg("flip").toInt() != 0);
    }
    if (server_.hasArg("demoMs")) {
        int d = server_.arg("demoMs").toInt();
        if (d < 1500) d = 1500;
        if (d > 15000) d = 15000;
        engine_.setDemoIntervalMs(static_cast<uint16_t>(d));
        prefs_.putUShort("demoMs", static_cast<uint16_t>(d));
    }
    if (server_.hasArg("hungryMin")) {
        int hm = server_.arg("hungryMin").toInt();
        if (hm < 0) hm = 0;
        if (hm > 120) hm = 120;
        engine_.setHungryIntervalMin(static_cast<uint16_t>(hm));
        prefs_.putUShort("hungryMin", static_cast<uint16_t>(hm));
    }
    if (server_.hasArg("wifiLowPwr")) {
        wifiLowPwr_ = (server_.arg("wifiLowPwr").toInt() != 0);
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        prefs_.putBool("wifiLowPwr", wifiLowPwr_);
    }
    if (server_.hasArg("touchMode")) {
        int tm = server_.arg("touchMode").toInt();
        if (tm < 0) tm = 0;
        if (tm > 2) tm = 2;
        inputs_.setTouchMode(static_cast<TouchActionMode>(tm));
        prefs_.putUChar("touchMode", static_cast<uint8_t>(tm));
    }
    if (server_.hasArg("imuMode")) {
        int im = server_.arg("imuMode").toInt();
        if (im < 0) im = 0;
        if (im > 2) im = 2;
        setImuModeAndSave(static_cast<ImuMode>(im));
    }
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleWifiSave() {
    String ssid = server_.arg("ssid");
    String pass = server_.arg("pass");
    ssid.trim();
    if (!addOrUpdateWifiSlot(ssid, pass)) {
        server_.send(400, "text/plain", "empty ssid");
        return;
    }
    prefs_.putBool("wifiOn", true);
    server_.send(200, "text/plain", "saved, rebooting");
    rebootAtMs_ = millis() + 800UL;
}

void WebPortal::handleWifiReset() {
    prefs_.remove("ssid");
    prefs_.remove("pass");
    for (uint8_t i = 0; i < MAX_WIFI_SLOTS; ++i) {
        char sk[6], pk[6];
        snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(i));
        snprintf(pk, sizeof(pk), "w%up", static_cast<unsigned>(i));
        prefs_.remove(sk);
        prefs_.remove(pk);
    }
    prefs_.putBool("wifiOn", true);
    server_.send(200, "text/plain", "cleared, rebooting");
    rebootAtMs_ = millis() + 800UL;
}

void WebPortal::handleWifiList() {
    char activeBuf[36];
    activeBuf[0] = '\0';
    if (!isApMode_ && WiFi.status() == WL_CONNECTED) {
        sanitizeName(WiFi.SSID(), activeBuf, sizeof(activeBuf));
    }

    String json = "{\"active\":\"";
    json += activeBuf;
    json += "\",\"ssids\":[";
    bool first = true;
    for (uint8_t i = 0; i < MAX_WIFI_SLOTS; ++i) {
        char sk[6];
        snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(i));
        String s = prefs_.getString(sk, "");
        if (s.length() == 0) continue;
        char safe[36];
        sanitizeName(s, safe, sizeof(safe));
        if (!first) json += ',';
        json += '"';
        json += safe;
        json += '"';
        first = false;
    }
    json += "]}";
    server_.send(200, "application/json", json);
}

void WebPortal::handleWifiAdd() {
    String ssid = server_.arg("ssid");
    String pass = server_.arg("pass");
    bool reboot = !server_.hasArg("reboot") || (server_.arg("reboot").toInt() != 0);
    if (!addOrUpdateWifiSlot(ssid, pass)) {
        server_.send(400, "text/plain", "empty ssid");
        return;
    }
    prefs_.putBool("wifiOn", true);
    server_.send(200, "text/plain", reboot ? "saved, rebooting" : "ok");
    if (reboot) {
        rebootAtMs_ = millis() + 800UL;
    }
}

void WebPortal::handleWifiDelete() {
    if (!server_.hasArg("index")) {
        server_.send(400, "text/plain", "missing index");
        return;
    }
    int idx = server_.arg("index").toInt();
    if (idx < 0 || idx >= MAX_WIFI_SLOTS) {
        server_.send(400, "text/plain", "bad index");
        return;
    }
    deleteWifiSlot(static_cast<uint8_t>(idx));
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleOtaComplete() {
    bool ok = !otaFailed_ && !Update.hasError();
    server_.sendHeader("Connection", "close");
    if (ok) {
        renderer_.renderOtaProgress(100, "REBOOTING");
        server_.send(200, "text/plain", "OK");
        rebootAtMs_ = millis() + 800UL;
    } else {
        engine_.showBannerText("OTA FAILED!", 3000);
        server_.send(500, "text/plain", Update.errorString());
    }
}

void WebPortal::handleOtaUpload() {
    HTTPUpload& upload = server_.upload();
    if (upload.status == UPLOAD_FILE_START) {
        otaFailed_    = false;
        otaWritten_   = 0;
        otaLastPct_   = 255;
        otaTotalSize_ = server_.clientContentLength();
        Serial.printf("Web OTA Start: %s (content-len: %u)\n",
                      upload.filename.c_str(),
                      static_cast<unsigned>(otaTotalSize_));

        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            otaFailed_ = true;
            Update.printError(Serial);
        } else {
            renderer_.renderOtaProgress(0, "WEB OTA");
        }
    } else if (upload.status == UPLOAD_FILE_WRITE && !otaFailed_) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            otaFailed_ = true;
            Update.printError(Serial);
        } else {
            otaWritten_ += upload.currentSize;
            if (otaTotalSize_ > 0) {
                uint8_t pct = static_cast<uint8_t>((otaWritten_ * 100UL) / otaTotalSize_);
                if (pct > 99) pct = 99;
                if (otaLastPct_ == 255 || pct >= otaLastPct_ + 5) {
                    otaLastPct_ = pct;
                    renderer_.renderOtaProgress(pct, "WEB OTA");
                }
            }
        }
    } else if (upload.status == UPLOAD_FILE_END && !otaFailed_) {
        if (Update.end(true)) {
            Serial.printf("Web OTA Success: %u bytes\n", static_cast<unsigned>(otaWritten_));
        } else {
            otaFailed_ = true;
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        otaFailed_ = true;
        Update.abort();
    }
}
#endif
