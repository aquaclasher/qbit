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

#if __has_include("ProvisionSecrets.h")
#include "ProvisionSecrets.h"
#endif

#ifndef FACTORY_MQTT_HOST
#define FACTORY_MQTT_HOST "aquaclasher-mqtt.duckdns.org"
#endif
#ifndef FACTORY_MQTT_PORT
#define FACTORY_MQTT_PORT 8883
#endif
#ifndef FACTORY_MQTT_USER
#define FACTORY_MQTT_USER "factory_boot"
#endif
#ifndef FACTORY_MQTT_PASS
#define FACTORY_MQTT_PASS ""
#endif
#ifndef FACTORY_CLAIM_SALT
#define FACTORY_CLAIM_SALT ""
#endif

namespace {
int8_t hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool findRawQueryValue(const char* query,
                       size_t qLen,
                       const char* key,
                       const char*& valPtr,
                       size_t& valLen) {
    if (!query || qLen == 0 || !key || !key[0]) return false;
    size_t kLen = strlen(key);
    size_t pos = 0;
    while (pos < qLen) {
        size_t amp = pos;
        while (amp < qLen && query[amp] != '&') ++amp;
        size_t eq = pos;
        while (eq < amp && query[eq] != '=') ++eq;
        if (eq < amp && (eq - pos) == kLen && strncmp(query + pos, key, kLen) == 0) {
            valPtr = query + eq + 1;
            valLen = amp - (eq + 1);
            return true;
        }
        pos = amp + 1;
    }
    return false;
}

bool parseQueryParam(const char* query,
                     size_t qLen,
                     const char* key,
                     char* out,
                     size_t outSize) {
    if (!out || outSize == 0) return false;
    out[0] = '\0';
    const char* raw = nullptr;
    size_t rawLen = 0;
    if (!findRawQueryValue(query, qLen, key, raw, rawLen)) return false;

    size_t j = 0;
    for (size_t i = 0; i < rawLen && j + 1 < outSize; ++i) {
        char c = raw[i];
        if (c == '+') {
            out[j++] = ' ';
        } else if (c == '%' && i + 2 < rawLen) {
            int8_t hi = hexVal(raw[i + 1]);
            int8_t lo = hexVal(raw[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out[j++] = static_cast<char>((hi << 4) | lo);
                i += 2;
            } else {
                out[j++] = c;
            }
        } else {
            out[j++] = c;
        }
    }
    out[j] = '\0';
    return true;
}
bool extractJsonStringField(const char* json, size_t len, const char* key, char* out, size_t outSize) {
    if (!json || !key || !out || outSize == 0) return false;
    out[0] = '\0';
    char needle[32];
    int nLen = snprintf(needle, sizeof(needle), "\"%s\"", key);
    if (nLen <= 0 || static_cast<size_t>(nLen) >= sizeof(needle)) return false;

    const char* end = json + len;
    const char* p   = json;
    while (p < end) {
        const char* hit = strstr(p, needle);
        if (!hit || hit >= end) return false;
        const char* c = hit + nLen;
        while (c < end && (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n')) ++c;
        if (c < end && *c == ':') {
            ++c;
            while (c < end && (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n')) ++c;
            if (c < end && *c == '"') {
                ++c;
                size_t j = 0;
                while (c < end && *c != '"' && j + 1 < outSize) {
                    if (*c == '\\' && (c + 1) < end) {
                        ++c;
                    }
                    out[j++] = *c++;
                }
                out[j] = '\0';
                return (j > 0);
            }
            return false;
        }
        p = hit + nLen;
    }
    return false;
}

uint32_t sha256Rotr(uint32_t v, uint8_t n) {
    return (v >> n) | (v << (32U - n));
}

void sha256Compute(const uint8_t* data, size_t len, uint8_t out[32]) {
    static constexpr uint32_t K[64] = {
        0x428a2f98UL, 0x71374491UL, 0xb5c0fbcfUL, 0xe9b5dba5UL, 0x3956c25bUL, 0x59f111f1UL, 0x923f82a4UL, 0xab1c5ed5UL,
        0xd807aa98UL, 0x12835b01UL, 0x243185beUL, 0x550c7dc3UL, 0x72be5d74UL, 0x80deb1feUL, 0x9bdc06a7UL, 0xc19bf174UL,
        0xe49b69c1UL, 0xefbe4786UL, 0x0fc19dc6UL, 0x240ca1ccUL, 0x2de92c6fUL, 0x4a7484aaUL, 0x5cb0a9dcUL, 0x76f988daUL,
        0x983e5152UL, 0xa831c66dUL, 0xb00327c8UL, 0xbf597fc7UL, 0xc6e00bf3UL, 0xd5a79147UL, 0x06ca6351UL, 0x14292967UL,
        0x27b70a85UL, 0x2e1b2138UL, 0x4d2c6dfcUL, 0x53380d13UL, 0x650a7354UL, 0x766a0abbUL, 0x81c2c92eUL, 0x92722c85UL,
        0xa2bfe8a1UL, 0xa81a664bUL, 0xc24b8b70UL, 0xc76c51a3UL, 0xd192e819UL, 0xd6990624UL, 0xf40e3585UL, 0x106aa070UL,
        0x19a4c116UL, 0x1e376c08UL, 0x2748774cUL, 0x34b0bcb5UL, 0x391c0cb3UL, 0x4ed8aa4aUL, 0x5b9cca4fUL, 0x682e6ff3UL,
        0x748f82eeUL, 0x78a5636fUL, 0x84c87814UL, 0x8cc70208UL, 0x90befffaUL, 0xa4506cebUL, 0xbef9a3f7UL, 0xc67178f2UL
    };
    uint32_t h[8] = {
        0x6a09e667UL, 0xbb67ae85UL, 0x3c6ef372UL, 0xa54ff53aUL,
        0x510e527fUL, 0x9b05688cUL, 0x1f83d9abUL, 0x5be0cd19UL
    };

    uint8_t block[64];
    size_t  idx    = 0;
    size_t  bitLen = len * 8U;

    auto compress = [&](const uint8_t b[64]) {
        uint32_t w[64];
        for (uint8_t i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(b[i * 4]) << 24) |
                   (static_cast<uint32_t>(b[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(b[i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(b[i * 4 + 3]);
        }
        for (uint8_t i = 16; i < 64; ++i) {
            uint32_t s0 = sha256Rotr(w[i - 15], 7) ^ sha256Rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = sha256Rotr(w[i - 2], 17) ^ sha256Rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b0 = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (uint8_t i = 0; i < 64; ++i) {
            uint32_t S1  = sha256Rotr(e, 6) ^ sha256Rotr(e, 11) ^ sha256Rotr(e, 25);
            uint32_t ch  = (e & f) ^ ((~e) & g);
            uint32_t t1  = hh + S1 + ch + K[i] + w[i];
            uint32_t S0  = sha256Rotr(a, 2) ^ sha256Rotr(a, 13) ^ sha256Rotr(a, 22);
            uint32_t maj = (a & b0) ^ (a & c) ^ (b0 & c);
            uint32_t t2  = S0 + maj;
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = b0; b0 = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b0; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f;  h[6] += g; h[7] += hh;
    };

    for (size_t i = 0; i < len; ++i) {
        block[idx++] = data[i];
        if (idx == 64U) {
            compress(block);
            idx = 0;
        }
    }
    block[idx++] = 0x80;
    if (idx > 56U) {
        while (idx < 64U) block[idx++] = 0;
        compress(block);
        idx = 0;
    }
    while (idx < 56U) block[idx++] = 0;
    uint64_t bl = static_cast<uint64_t>(bitLen);
    for (uint8_t i = 0; i < 8; ++i) {
        block[56 + i] = static_cast<uint8_t>((bl >> (56U - i * 8U)) & 0xFFU);
    }
    compress(block);

    for (uint8_t i = 0; i < 8; ++i) {
        out[i * 4]     = static_cast<uint8_t>((h[i] >> 24) & 0xFFU);
        out[i * 4 + 1] = static_cast<uint8_t>((h[i] >> 16) & 0xFFU);
        out[i * 4 + 2] = static_cast<uint8_t>((h[i] >> 8) & 0xFFU);
        out[i * 4 + 3] = static_cast<uint8_t>(h[i] & 0xFFU);
    }
}
} // namespace

struct WebPortal::ArgView {
    const WebServer* srv;
    const char*      query;
    size_t           qLen;

    bool get(const char* key, char* out, size_t outSize) const {
        if (!out || outSize == 0) return false;
        out[0] = '\0';
        if (srv != nullptr) {
            if (!srv->hasArg(key)) return false;
            const String& v = srv->arg(key);
            size_t len = v.length();
            if (len >= outSize) len = outSize - 1;
            memcpy(out, v.c_str(), len);
            out[len] = '\0';
            return true;
        }
        return parseQueryParam(query, qLen, key, out, outSize);
    }
};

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

void WebPortal::sanitizeToken(const String& in, char* out, size_t maxLen) {
    size_t j = 0;
    for (size_t i = 0; i < in.length() && j + 1 < maxLen; ++i) {
        char c = in[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_') {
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
      mqttClient_(tlsClient_),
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
      otaFailed_(false),
      otaActive_(false),
      cloudEnabled_(false),
      cloudStatusDirty_(false),
      cloudPort_(8883),
      awaitProvision_(false),
      pendingClearProvisionRetain_(false),
      connectedAsBootstrap_(false),
      lastCloudStatusMs_(0),
      nextCloudRetryMs_(0),
      cloudRetryDelayMs_(5000UL),
      tutorialCb_(nullptr) {
    snprintf(botName_, sizeof(botName_), "MOCHI");
    userName_[0]       = '\0';
    cloudHost_[0]      = '\0';
    cloudUser_[0]      = '\0';
    cloudPass_[0]      = '\0';
    deviceId_[0]       = '\0';
    claimCode_[0]      = '\0';
    topicCmd_[0]       = '\0';
    topicStatus_[0]    = '\0';
    topicOnline_[0]    = '\0';
    topicProvision_[0] = '\0';
}

void WebPortal::begin(bool deferWifiForIntro) {
    prefs_.begin("mochi", false);
    contrast_        = prefs_.getUChar("contrast", 200);
    flip_            = prefs_.getBool("flip", false);
    wifiLowPwr_      = prefs_.getBool("wifiLowPwr", true);
    wifiEnabled_     = prefs_.getBool("wifiOn", true);
    uint8_t touchMd    = prefs_.getUChar("touchMode", 0);
    uint8_t imuMd      = prefs_.getUChar("imuMode", 0);
    uint16_t demoMs    = prefs_.getUShort("demoMs", DEMO_CYCLE_MS);
    uint16_t hungryMin = prefs_.getUShort("hungryMin", 2);
    uint16_t waterMin  = prefs_.getUShort("waterMin", 0);
    float bx           = prefs_.getFloat("mpuBx", 0.0f);
    float by         = prefs_.getFloat("mpuBy", 0.0f);
    float bz         = prefs_.getFloat("mpuBz", 0.0f);
    float bCal       = prefs_.getFloat("battCal", 1.0f);
    battery_.setCalFactor(bCal);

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
    engine_.setWaterIntervalMin(waterMin);

    migrateLegacyWifi();
    initCloudConfig();

    mqttClient_.setBufferSize(2304);
    mqttClient_.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
        handleCloudMessage(topic, payload, length);
    });

    setupRoutes();
    routesReady_ = true;

    if (deferWifiForIntro) {
        wifiEnabled_ = false;
        isApMode_    = false;
        WiFi.mode(WIFI_OFF);
        Serial.println(F("First-boot intro pending: Wi-Fi deferred until user enables it"));
        return;
    }

    if (wifiEnabled_) {
        startWifiStack(false);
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

void WebPortal::startWifiStack(bool silentScreen) {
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
        if (!silentScreen) {
            engine_.showBannerText("WIFI...", WIFI_CONNECT_TIMEOUT_MS);
            renderer_.render(engine_.getRenderEyes(),
                             engine_.getRenderMouth(),
                             engine_.getEmotion(),
                             engine_.getAnimPhaseMs(),
                             engine_.getBannerText(),
                             engine_.isWinkClosed());
        }

        WiFi.mode(WIFI_STA);
        delay(100);
        WiFi.setHostname(MDNS_HOSTNAME);

        uint8_t chosenIdx = 0;
        if (slotCount > 1) {
            String prefSsid = prefs_.getString("wPref", "");
            prefSsid.trim();
            int  nFound    = WiFi.scanNetworks(false, false);
            int  bestRssi  = -999;
            bool prefFound = false;
            for (int n = 0; n < nFound; ++n) {
                String cand = WiFi.SSID(n);
                int rssi = WiFi.RSSI(n);
                for (uint8_t s = 0; s < slotCount; ++s) {
                    if (cand == ssids[s]) {
                        if (prefSsid.length() > 0 && cand == prefSsid) {
                            chosenIdx = s;
                            prefFound = true;
                            break;
                        }
                        if (!prefFound && rssi > bestRssi) {
                            bestRssi  = rssi;
                            chosenIdx = s;
                        }
                    }
                }
                if (prefFound) break;
            }
            WiFi.scanDelete();
        }

        Serial.print(F("Connecting to Wi-Fi: "));
        Serial.println(ssids[chosenIdx]);
        WiFi.begin(ssids[chosenIdx].c_str(), passes[chosenIdx].c_str());
        // Apply TX power & disable sleep AFTER WiFi.begin() so SuperMini doesn't brownout/self-jam at 19.5 dBm
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        WiFi.setSleep(false);

        uint32_t startMs = millis();
        while (WiFi.status() != WL_CONNECTED &&
               (millis() - startMs < WIFI_CONNECT_TIMEOUT_MS)) {
            delay(150);
        }
        connected = (WiFi.status() == WL_CONNECTED);
        if (!connected) {
            Serial.printf("Wi-Fi connect failed (status=%d), starting SoftAP\n",
                          static_cast<int>(WiFi.status()));
        }
    }

    if (connected) {
        isApMode_ = false;
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        WiFi.setSleep(true); // Power-save modem sleep until WebApp / APK is active
        Serial.print(F("Wi-Fi connected! IP: "));
        Serial.println(WiFi.localIP());
    } else {
        isApMode_ = true;
        WiFi.mode(WIFI_AP);
        delay(150); // Allow esp_netif to initialize before softAP on esp32 3.x/4.x
        WiFi.softAP(AP_SSID, AP_PASS);
        delay(250);
        WiFi.setSleep(false);
        WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
        Serial.print(F("Started SoftAP: "));
        Serial.print(AP_SSID);
        Serial.print(F(" (pass: "));
        Serial.print(AP_PASS);
        Serial.print(F(") IP: "));
        Serial.println(WiFi.softAPIP());
    }

    if (!isApMode_) {
        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("http", "tcp", 80);
            Serial.print(F("mDNS active: http://"));
            Serial.print(MDNS_HOSTNAME);
            Serial.println(F(".local"));
        }
        setupArduinoOta();
    }

    server_.begin();
    server_.enableDelay(false);
    streamUdp_.begin(STREAM_UDP_PORT);
    nextCloudRetryMs_  = millis() + 2000UL;
    cloudRetryDelayMs_ = 5000UL;

    if (!silentScreen) {
        if (isApMode_) {
            engine_.showBannerText("AP:192.168.4.1", 3500);
        } else {
            engine_.showBannerText("mochi.local", 3500);
        }
    }
}

void WebPortal::stopWifiStack(bool silentScreen) {
    battery_.notifyLoadChange(millis());
    highPerfWifi_       = false;
    lastClientActiveMs_ = 0;
    if (mqttClient_.connected()) {
        mqttClient_.publish(topicOnline_, "0", true);
        mqttClient_.disconnect();
    }
    tlsClient_.stop();
    clockWeather_.exit();
    streamUdp_.stop();
    server_.stop();
    if (!isApMode_) {
        ArduinoOTA.end();
        MDNS.end();
    }
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_OFF);
    Serial.println(F("Wi-Fi OFF"));
    if (!silentScreen) {
        engine_.showBannerText("WIFI OFF", 2000);
    }
}

void WebPortal::setWifiEnabled(bool enabled, bool savePref, bool silentScreen) {
    if (wifiEnabled_ == enabled) return;
    wifiEnabled_ = enabled;
    if (savePref) {
        prefs_.putBool("wifiOn", wifiEnabled_);
    }
    if (wifiEnabled_) {
        startWifiStack(silentScreen);
    } else {
        stopWifiStack(silentScreen);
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

bool WebPortal::calibrateBatteryAndSave(uint16_t targetMv) {
    if (targetMv == 0U) {
        battery_.resetCalibration();
        prefs_.remove("battCal");
        engine_.showBannerText("BATT CAL RST", 2000);
        return true;
    }
    float cal = 1.0f;
    if (!battery_.calibrateToTargetMv(targetMv, cal)) {
        engine_.showBannerText("NO BATTERY!", 2000);
        return false;
    }
    prefs_.putFloat("battCal", cal);
    engine_.showBannerText("BATT CAL OK!", 2000);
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
        if (!isApMode_) {
            ArduinoOTA.handle();
        }
        pollUdpStream(nowMs);

        if (!isApMode_ && highPerfWifi_ &&
            static_cast<uint32_t>(nowMs - lastClientActiveMs_) >= 15000UL) {
            WiFi.setSleep(true);
            highPerfWifi_ = false;
            battery_.notifyLoadChange(nowMs);
        }

        if (!isApMode_ && !otaActive_ &&
            WiFi.status() == WL_CONNECTED &&
            !games_.isStreaming()) {
            updateCloud(nowMs);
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
    server_.on("/api/emotion", HTTP_POST, [this]() { handleHttpCmd("emotion"); });
    server_.on("/api/gaze", HTTP_POST, [this]() { handleHttpCmd("gaze"); });
    server_.on("/api/action", HTTP_POST, [this]() { handleHttpCmd("action"); });
    server_.on("/api/banner", HTTP_POST, [this]() { handleHttpCmd("banner"); });
    server_.on("/api/macro", HTTP_POST, [this]() { handleHttpCmd("macro"); });
    server_.on("/api/pomodoro", HTTP_POST, [this]() { handleHttpCmd("pomodoro"); });
    server_.on("/api/game", HTTP_POST, [this]() { handleHttpCmd("game"); });
    server_.on("/api/bitmap", HTTP_POST, [this]() { handleHttpCmd("bitmap"); });
    server_.on("/api/clock", HTTP_POST, [this]() { handleHttpCmd("clock"); });
    server_.on("/api/identity", HTTP_POST, [this]() { handleHttpCmd("identity"); });
    server_.on("/api/calibrate", HTTP_POST, [this]() { handleHttpCmd("calibrate"); });
    server_.on("/api/settings", HTTP_POST, [this]() { handleHttpCmd("settings"); });
    server_.on("/api/cloud", HTTP_GET, [this]() { markClientActive(millis()); handleCloudGet(); });
    server_.on("/api/cloud", HTTP_POST, [this]() { markClientActive(millis()); handleCloudSave(); });
    server_.on("/api/cloud/reset", HTTP_POST, [this]() { markClientActive(millis()); handleCloudReset(); });
    server_.on("/api/provision/info", HTTP_GET, [this]() { markClientActive(millis()); handleProvisionInfo(); });
    server_.on("/api/wifi", HTTP_POST, [this]() { markClientActive(millis()); handleWifiSave(); });
    server_.on("/api/wifi/reset", HTTP_POST, [this]() { markClientActive(millis()); handleWifiReset(); });
    server_.on("/api/wifi/list", HTTP_GET, [this]() { markClientActive(millis()); handleWifiList(); });
    server_.on("/api/wifi/scan", HTTP_GET, [this]() { markClientActive(millis()); handleWifiScan(); });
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
        otaActive_  = true;
        otaLastPct_ = 255;
        if (mqttClient_.connected()) {
            mqttClient_.disconnect();
        }
        tlsClient_.stop();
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
        otaActive_ = false;
        renderer_.renderOtaProgress(100, "REBOOTING");
    });

    ArduinoOTA.onError([this](ota_error_t error) {
        (void)error;
        otaActive_ = false;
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

void WebPortal::buildStatusJson(char* out, size_t outSize) {
    IPAddress ip   = isApMode_ ? WiFi.softAPIP() : WiFi.localIP();
    int       rssi = isApMode_ ? 0 : WiFi.RSSI();
    char      ipStr[20];
    snprintf(ipStr, sizeof(ipStr), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);

    snprintf(
        out,
        outSize,
        "{\"emotion\":%u,\"autoDemo\":%s,\"living\":%s,\"demoMs\":%u,\"hungryMin\":%u,\"waterMin\":%u,\"contrast\":%u,\"flip\":%s,"
        "\"wifiLowPwr\":%s,\"wifiOn\":%s,\"touchMode\":%u,\"imuMode\":%u,\"deskActive\":%s,"
        "\"clockActive\":%s,\"botName\":\"%s\",\"userName\":\"%s\","
        "\"modeId\":%u,\"bestJump\":%u,\"bestReflex\":%u,\"bestFlappy\":%u,"
        "\"bestStack\":%u,\"bestBreakout\":%u,\"bestSpace\":%u,"
        "\"battPresent\":%s,\"battMv\":%u,\"battPct\":%u,\"battState\":\"%s\",\"battCal\":%.3f,"
        "\"udpPort\":%u,\"udpRx\":%lu,\"udpLost\":%lu,\"udpBuf\":%u,\"udpBufCap\":%u,"
        "\"pomodoroActive\":%s,\"pomodoroBreak\":%s,\"pomodoroSec\":%lu,\"karaoke\":%s,\"imu\":%s,\"mode\":\"%s\","
        "\"ip\":\"%s\",\"rssi\":%d,\"cpuMhz\":%u,\"heap\":%lu,\"uptime\":%lu,\"fw\":\"%s\","
        "\"cloudEn\":%s,\"cloudOk\":%s,\"deviceId\":\"%s\"}",
        static_cast<unsigned>(engine_.getEmotion()),
        engine_.isAutoDemo() ? "true" : "false",
        engine_.isLivingMode() ? "true" : "false",
        static_cast<unsigned>(engine_.getDemoIntervalMs()),
        static_cast<unsigned>(engine_.getHungryIntervalMin()),
        static_cast<unsigned>(engine_.getWaterIntervalMin()),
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
        static_cast<double>(battery_.getCalFactor()),
        static_cast<unsigned>(STREAM_UDP_PORT),
        static_cast<unsigned long>(games_.getStreamRxCount()),
        static_cast<unsigned long>(games_.getStreamLostCount()),
        static_cast<unsigned>(games_.getStreamBufCount()),
        static_cast<unsigned>(games_.getStreamBufCap()),
        engine_.isPomodoroActive() ? "true" : "false",
        engine_.isPomodoroBreak() ? "true" : "false",
        static_cast<unsigned long>(engine_.getPomodoroRemainingSec()),
        engine_.isKaraoke() ? "true" : "false",
        inputs_.isMpuPresent() ? "true" : "false",
        isApMode_ ? "AP" : "STA",
        ipStr,
        rssi,
        static_cast<unsigned>(getCpuFrequencyMhz()),
        static_cast<unsigned long>(ESP.getFreeHeap()),
        static_cast<unsigned long>(millis() / 1000UL),
        FIRMWARE_VERSION,
        cloudEnabled_ ? "true" : "false",
        mqttClient_.connected() ? "true" : "false",
        deviceId_
    );
}

void WebPortal::handleStatus() {
    char json[1088];
    buildStatusJson(json, sizeof(json));
    server_.send(200, "application/json", json);
}

void WebPortal::handleHttpCmd(const char* cmd) {
    markClientActive(millis());
    ArgView args{&server_, nullptr, 0};
    int code = 200;
    const char* msg = "ok";
    executeCommand(cmd, args, code, msg);
    server_.send(code, "text/plain", msg);
    if (code == 200) {
        cloudStatusDirty_ = true;
    }
}

void WebPortal::executeCommand(const char* cmd,
                               const ArgView& args,
                               int& httpCode,
                               const char*& replyMsg) {
    httpCode = 200;
    replyMsg = "ok";
    char buf[40];

    if (strcmp(cmd, "ping") == 0) {
        return;
    }

    if (strcmp(cmd, "emotion") == 0) {
        if (!args.get("id", buf, sizeof(buf))) {
            httpCode = 400;
            replyMsg = "missing id";
            return;
        }
        int id = atoi(buf);
        if (id < 0 || id >= static_cast<int>(EmotionID::COUNT)) {
            id = 0;
        }
        clockWeather_.exit();
        games_.exitToFace();
        engine_.notifyInteraction();
        engine_.setAutoDemo(false);
        engine_.setEmotion(static_cast<EmotionID>(id));
        return;
    }

    if (strcmp(cmd, "gaze") == 0) {
        engine_.notifyInteraction();
        if (args.get("center", buf, sizeof(buf)) && strcmp(buf, "1") == 0) {
            engine_.clearGaze();
            games_.setExternalTilt(0.0f, 0.0f, millis());
            return;
        }
        float x = args.get("x", buf, sizeof(buf)) ? static_cast<float>(atof(buf)) : 0.0f;
        float y = args.get("y", buf, sizeof(buf)) ? static_cast<float>(atof(buf)) : 0.0f;
        if (games_.needsTilt()) {
            games_.setExternalTilt(x, y, millis());
        } else {
            engine_.setGaze(x, y);
        }
        return;
    }

    if (strcmp(cmd, "action") == 0) {
        engine_.notifyInteraction();
        buf[0] = '\0';
        args.get("type", buf, sizeof(buf));
        if (strcmp(buf, "blink") == 0) {
            engine_.triggerBlink();
        } else if (strcmp(buf, "tap") == 0) {
            engine_.triggerTap();
        } else if (strcmp(buf, "shake") == 0) {
            engine_.triggerShake();
        } else if (strcmp(buf, "feed") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerFeed();
        } else if (strcmp(buf, "water") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerWaterReminder();
        } else if (strcmp(buf, "drink") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerDrink();
        } else if (strcmp(buf, "wake") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerGentleWake();
        } else if (strcmp(buf, "battlow") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerBatteryAnim(BatteryState::LOW_BATTERY);
        } else if (strcmp(buf, "battfull") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.triggerBatteryAnim(BatteryState::FULL);
        } else if (strcmp(buf, "karaoke") == 0) {
            char onBuf[8];
            bool enable = args.get("on", onBuf, sizeof(onBuf))
                              ? (atoi(onBuf) != 0)
                              : !engine_.isKaraoke();
            char titleBuf[24] = {0};
            args.get("title", titleBuf, sizeof(titleBuf));
            if (enable) {
                clockWeather_.exit();
                games_.exitToFace();
            }
            engine_.triggerKaraoke(enable, titleBuf);
        } else if (strcmp(buf, "next") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.setAutoDemo(false);
            engine_.nextEmotion();
        } else if (strcmp(buf, "autodemo") == 0) {
            clockWeather_.exit();
            games_.exitToFace();
            engine_.setAutoDemo(!engine_.isAutoDemo());
        } else if (strcmp(buf, "living") == 0) {
            engine_.setLivingMode(!engine_.isLivingMode());
            if (engine_.isLivingMode()) {
                engine_.setAutoDemo(false);
            }
        } else if (strcmp(buf, "tutorial") == 0) {
            bool armOnly = args.get("arm", buf, sizeof(buf)) && (atoi(buf) != 0);
            if (tutorialCb_ != nullptr) {
                tutorialCb_(armOnly);
            }
            replyMsg = armOnly ? "first boot armed" : "intro started";
        } else if (strcmp(buf, "battcal") == 0) {
            uint16_t targetMv = args.get("mv", buf, sizeof(buf))
                                    ? static_cast<uint16_t>(atoi(buf))
                                    : 4200U;
            if (!calibrateBatteryAndSave(targetMv)) {
                httpCode = 400;
                replyMsg = "battery not detected";
            } else {
                replyMsg = (targetMv == 0U) ? "battery cal reset" : "battery calibrated";
            }
        } else {
            httpCode = 400;
            replyMsg = "unknown action";
        }
        return;
    }

    if (strcmp(cmd, "banner") == 0) {
        engine_.notifyInteraction();
        char bmsg[32] = {0};
        args.get("msg", bmsg, sizeof(bmsg));
        uint16_t ms = args.get("ms", buf, sizeof(buf))
                          ? static_cast<uint16_t>(atoi(buf))
                          : 3000;
        if (ms < 500) ms = 500;
        bool dockRight = args.get("right", buf, sizeof(buf)) && (atoi(buf) != 0);
        clockWeather_.exit();
        games_.exitToFace();
        engine_.showBannerText(bmsg, ms, dockRight);
        return;
    }

    if (strcmp(cmd, "macro") == 0) {
        engine_.notifyInteraction();
        int id = args.get("id", buf, sizeof(buf)) ? atoi(buf) : 0;
        if (id < 0 || id > 5) id = 0;
        clockWeather_.exit();
        games_.exitToFace();
        engine_.playMacro(static_cast<uint8_t>(id));
        return;
    }

    if (strcmp(cmd, "pomodoro") == 0) {
        int mins = args.get("min", buf, sizeof(buf)) ? atoi(buf) : 0;
        clockWeather_.exit();
        games_.exitToFace();
        if (mins <= 0) {
            engine_.stopPomodoro();
        } else {
            engine_.startPomodoro(static_cast<uint16_t>(mins));
        }
        return;
    }

    if (strcmp(cmd, "game") == 0) {
        buf[0] = '\0';
        args.get("mode", buf, sizeof(buf));
        uint32_t now = millis();
        clockWeather_.exit();
        if (strcmp(buf, "face") == 0) {
            games_.exitToFace();
        } else if (strcmp(buf, "jump") == 0) {
            games_.startJumpGame(now);
        } else if (strcmp(buf, "reflex") == 0) {
            games_.startReflexGame(now);
        } else if (strcmp(buf, "flappy") == 0) {
            games_.startFlappyGame(now);
        } else if (strcmp(buf, "stacker") == 0) {
            games_.startStackerGame(now);
        } else if (strcmp(buf, "breakout") == 0) {
            games_.startBreakoutGame(now);
        } else if (strcmp(buf, "space") == 0) {
            games_.startSpaceGame(now);
        } else if (strcmp(buf, "tilt") == 0) {
            float x = args.get("x", buf, sizeof(buf)) ? static_cast<float>(atof(buf)) : 0.0f;
            float y = args.get("y", buf, sizeof(buf)) ? static_cast<float>(atof(buf)) : 0.0f;
            games_.setExternalTilt(x, y, now);
        } else if (strcmp(buf, "tap") == 0) {
            games_.onTap(now);
        } else {
            httpCode = 400;
            replyMsg = "unknown game mode";
        }
        return;
    }

    if (strcmp(cmd, "bitmap") == 0) {
        clockWeather_.exit();
        if (args.get("clear", buf, sizeof(buf)) && strcmp(buf, "1") == 0) {
            games_.exitToFace();
            return;
        }
        String httpHexBacking;
        const char* hexPtr = nullptr;
        size_t hexLen = 0;
        if (args.srv != nullptr) {
            if (!args.srv->hasArg("hex")) {
                httpCode = 400;
                replyMsg = "missing hex";
                return;
            }
            httpHexBacking = args.srv->arg("hex");
            hexPtr = httpHexBacking.c_str();
            hexLen = httpHexBacking.length();
        } else if (!findRawQueryValue(args.query, args.qLen, "hex", hexPtr, hexLen)) {
            httpCode = 400;
            replyMsg = "missing hex";
            return;
        }
        if (hexLen < 2048) {
            httpCode = 400;
            replyMsg = "expected 2048 hex chars";
            return;
        }
        uint8_t img[1024];
        for (size_t i = 0; i < 1024; ++i) {
            int8_t hi = hexVal(hexPtr[i * 2]);
            int8_t lo = hexVal(hexPtr[i * 2 + 1]);
            if (hi < 0 || lo < 0) {
                httpCode = 400;
                replyMsg = "invalid hex";
                return;
            }
            img[i] = static_cast<uint8_t>((hi << 4) | lo);
        }
        games_.setCustomBitmap(img);
        return;
    }

    if (strcmp(cmd, "clock") == 0) {
        bool open = args.get("open", buf, sizeof(buf))
                        ? (atoi(buf) != 0)
                        : !clockWeather_.isActive();
        if (open) {
            if (WiFi.status() != WL_CONNECTED) {
                httpCode = 400;
                replyMsg = "connect to home Wi-Fi first";
                return;
            }
            games_.exitToFace();
            clockWeather_.enter(millis());
        } else {
            clockWeather_.exit();
        }
        return;
    }

    if (strcmp(cmd, "identity") == 0) {
        if (args.get("botName", buf, sizeof(buf))) {
            String bn = String(buf);
            bn.trim();
            if (bn.length() == 0) bn = "MOCHI";
            sanitizeName(bn, botName_, sizeof(botName_));
            if (botName_[0] == '\0') snprintf(botName_, sizeof(botName_), "MOCHI");
        }
        if (args.get("userName", buf, sizeof(buf))) {
            String un = String(buf);
            un.trim();
            sanitizeName(un, userName_, sizeof(userName_));
        }
        prefs_.putString("botName", botName_);
        prefs_.putString("userName", userName_);
        if (userName_[0] != '\0') {
            char greet[BANNER_BUF_SIZE];
            snprintf(greet, sizeof(greet), "HI %s!", userName_);
            engine_.showBannerText(greet, 2500);
        }
        return;
    }

    if (strcmp(cmd, "calibrate") == 0) {
        if (!calibrateAndSaveImu()) {
            httpCode = 400;
            replyMsg = "imu not detected";
        }
        return;
    }

    if (strcmp(cmd, "settings") == 0) {
        if (args.get("contrast", buf, sizeof(buf))) {
            int c = atoi(buf);
            if (c < 0) c = 0;
            if (c > 255) c = 255;
            setContrastAndSave(static_cast<uint8_t>(c));
        }
        if (args.get("flip", buf, sizeof(buf))) {
            setFlipAndSave(atoi(buf) != 0);
        }
        if (args.get("demoMs", buf, sizeof(buf))) {
            int d = atoi(buf);
            if (d < 1500) d = 1500;
            if (d > 15000) d = 15000;
            engine_.setDemoIntervalMs(static_cast<uint16_t>(d));
            prefs_.putUShort("demoMs", static_cast<uint16_t>(d));
        }
        if (args.get("hungryMin", buf, sizeof(buf))) {
            int hm = atoi(buf);
            if (hm < 0) hm = 0;
            if (hm > 120) hm = 120;
            engine_.setHungryIntervalMin(static_cast<uint16_t>(hm));
            prefs_.putUShort("hungryMin", static_cast<uint16_t>(hm));
        }
        if (args.get("waterMin", buf, sizeof(buf))) {
            int wm = atoi(buf);
            if (wm < 0) wm = 0;
            if (wm > 240) wm = 240;
            engine_.setWaterIntervalMin(static_cast<uint16_t>(wm));
            prefs_.putUShort("waterMin", static_cast<uint16_t>(wm));
        }
        if (args.get("wifiLowPwr", buf, sizeof(buf))) {
            wifiLowPwr_ = (atoi(buf) != 0);
            WiFi.setTxPower(wifiLowPwr_ ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
            prefs_.putBool("wifiLowPwr", wifiLowPwr_);
        }
        if (args.get("touchMode", buf, sizeof(buf))) {
            int tm = atoi(buf);
            if (tm < 0) tm = 0;
            if (tm > 2) tm = 2;
            inputs_.setTouchMode(static_cast<TouchActionMode>(tm));
            prefs_.putUChar("touchMode", static_cast<uint8_t>(tm));
        }
        if (args.get("imuMode", buf, sizeof(buf))) {
            int im = atoi(buf);
            if (im < 0) im = 0;
            if (im > 2) im = 2;
            setImuModeAndSave(static_cast<ImuMode>(im));
        }
        return;
    }

    httpCode = 404;
    replyMsg = "unknown cmd";
}

void WebPortal::initCloudConfig() {
    cloudEnabled_ = prefs_.getBool("cldOn", false);
    cloudPort_    = prefs_.getUShort("cldPort", 8883);
    if (cloudPort_ == 0) cloudPort_ = 8883;

    String host = prefs_.getString("cldHost", "");
    host.trim();
    sanitizeName(host, cloudHost_, sizeof(cloudHost_));

    String usr = prefs_.getString("cldUser", "");
    usr.trim();
    sanitizeName(usr, cloudUser_, sizeof(cloudUser_));

    String pwd = prefs_.getString("cldPass", "");
    size_t pLen = pwd.length();
    if (pLen >= sizeof(cloudPass_)) pLen = sizeof(cloudPass_) - 1;
    memcpy(cloudPass_, pwd.c_str(), pLen);
    cloudPass_[pLen] = '\0';

    String did = prefs_.getString("cldId", "");
    did.trim();
    sanitizeToken(did, deviceId_, sizeof(deviceId_));
    if (deviceId_[0] == '\0') {
        uint64_t mac = ESP.getEfuseMac();
        snprintf(
            deviceId_,
            sizeof(deviceId_),
            "qbit-%02x%02x%02x",
            static_cast<unsigned>((mac >> 24) & 0xFFU),
            static_cast<unsigned>((mac >> 32) & 0xFFU),
            static_cast<unsigned>((mac >> 40) & 0xFFU)
        );
    }

    computeClaimCode();
    rebuildCloudTopics();
    awaitProvision_ = (cloudUser_[0] == '\0' &&
                       FACTORY_MQTT_PASS[0] != '\0' &&
                       cloudEnabled_);
}

void WebPortal::computeClaimCode() {
    if (FACTORY_CLAIM_SALT[0] == '\0') {
        claimCode_[0] = '\0';
        return;
    }
    char input[96];
    int n = snprintf(input, sizeof(input), "%s:%s", deviceId_, FACTORY_CLAIM_SALT);
    if (n <= 0 || static_cast<size_t>(n) >= sizeof(input)) {
        claimCode_[0] = '\0';
        return;
    }
    uint8_t digest[32];
    sha256Compute(reinterpret_cast<const uint8_t*>(input), static_cast<size_t>(n), digest);

    snprintf(claimCode_, sizeof(claimCode_), "%02X%02X-%02X%02X",
             digest[0], digest[1], digest[2], digest[3]);
}

void WebPortal::rebuildCloudTopics() {
    snprintf(topicCmd_, sizeof(topicCmd_), "qbit/%s/cmd", deviceId_);
    snprintf(topicStatus_, sizeof(topicStatus_), "qbit/%s/status", deviceId_);
    snprintf(topicOnline_, sizeof(topicOnline_), "qbit/%s/online", deviceId_);
    snprintf(topicProvision_, sizeof(topicProvision_), "qbit/%s/provision", deviceId_);
}

void WebPortal::publishCloudStatus(uint32_t nowMs) {
    if (!mqttClient_.connected()) return;
    char json[1088];
    buildStatusJson(json, sizeof(json));
    mqttClient_.publish(topicStatus_, json, true);
    lastCloudStatusMs_ = nowMs;
    cloudStatusDirty_  = false;
}

void WebPortal::handleCloudMessage(char* topic, uint8_t* payload, unsigned int length) {
    if (!payload || length == 0 || length > 2250) return;

    // Handle zero-touch MQTT provisioning payload received via factory_boot
    if (topic != nullptr && strcmp(topic, topicProvision_) == 0) {
        char jsonBuf[256];
        size_t copyLen = (length < sizeof(jsonBuf) - 1) ? static_cast<size_t>(length) : (sizeof(jsonBuf) - 1);
        memcpy(jsonBuf, payload, copyLen);
        jsonBuf[copyLen] = '\0';

        char newUser[64];
        char newPass[64];
        if (extractJsonStringField(jsonBuf, copyLen, "mqtt_user", newUser, sizeof(newUser)) &&
            extractJsonStringField(jsonBuf, copyLen, "mqtt_pass", newPass, sizeof(newPass))) {
            strncpy(cloudHost_, FACTORY_MQTT_HOST, sizeof(cloudHost_) - 1);
            cloudHost_[sizeof(cloudHost_) - 1] = '\0';
            cloudPort_ = FACTORY_MQTT_PORT;
            strncpy(cloudUser_, newUser, sizeof(cloudUser_) - 1);
            cloudUser_[sizeof(cloudUser_) - 1] = '\0';
            strncpy(cloudPass_, newPass, sizeof(cloudPass_) - 1);
            cloudPass_[sizeof(cloudPass_) - 1] = '\0';
            cloudEnabled_ = true;

            prefs_.putBool("cldOn", true);
            prefs_.putString("cldHost", cloudHost_);
            prefs_.putUShort("cldPort", cloudPort_);
            prefs_.putString("cldUser", cloudUser_);
            prefs_.putString("cldPass", cloudPass_);

            awaitProvision_              = false;
            pendingClearProvisionRetain_ = true;
            connectedAsBootstrap_        = false;
            mqttClient_.disconnect();
            tlsClient_.stop();
            nextCloudRetryMs_  = millis() + 350UL;
            cloudRetryDelayMs_ = 5000UL;
            engine_.showBannerText("CLOUD LINKED!", 2600);
            Serial.printf("Cloud provisioned for user '%s'\n", cloudUser_);
        }
        return;
    }

    const char* raw = reinterpret_cast<const char*>(payload);
    size_t len = static_cast<size_t>(length);
    while (len > 0 && (raw[len - 1] == '\r' || raw[len - 1] == '\n' || raw[len - 1] == ' ')) {
        --len;
    }
    if (len == 0) return;

    size_t qPos = 0;
    while (qPos < len && raw[qPos] != '?') ++qPos;

    char cmd[18];
    size_t cmdLen = (qPos < sizeof(cmd) - 1) ? qPos : (sizeof(cmd) - 1);
    memcpy(cmd, raw, cmdLen);
    cmd[cmdLen] = '\0';

    const char* query = (qPos < len) ? (raw + qPos + 1) : nullptr;
    size_t qLen       = (qPos < len) ? (len - qPos - 1) : 0;

    ArgView args{nullptr, query, qLen};
    int code = 200;
    const char* msg = "ok";
    executeCommand(cmd, args, code, msg);

    markClientActive(millis());
    if (code == 200) {
        cloudStatusDirty_ = true;
    }
}

void WebPortal::updateCloud(uint32_t nowMs) {
    bool useBootstrap = (awaitProvision_ &&
                         cloudUser_[0] == '\0' &&
                         FACTORY_MQTT_PASS[0] != '\0');
    bool useNormal = (cloudEnabled_ &&
                      cloudHost_[0] != '\0' &&
                      cloudUser_[0] != '\0');

    if (!useBootstrap && !useNormal) {
        if (mqttClient_.connected()) {
            if (!connectedAsBootstrap_) {
                mqttClient_.publish(topicOnline_, "0", true);
            }
            mqttClient_.disconnect();
        }
        connectedAsBootstrap_ = false;
        tlsClient_.stop();
        return;
    }

    if (mqttClient_.connected()) {
        mqttClient_.loop();
        if (!connectedAsBootstrap_ &&
            ((cloudStatusDirty_ && (nowMs - lastCloudStatusMs_ >= 250UL)) ||
             (nowMs - lastCloudStatusMs_ >= 30000UL))) {
            publishCloudStatus(nowMs);
        }
        return;
    }

    if (static_cast<int32_t>(nowMs - nextCloudRetryMs_) < 0) {
        return;
    }

    tlsClient_.setInsecure();
    tlsClient_.setHandshakeTimeout(5);
    tlsClient_.setTimeout(4000);
    tlsClient_.setConnectionTimeout(4000);

    const char* brokerHost = useBootstrap ? FACTORY_MQTT_HOST : cloudHost_;
    uint16_t    brokerPort = useBootstrap ? static_cast<uint16_t>(FACTORY_MQTT_PORT) : cloudPort_;

    mqttClient_.setServer(brokerHost, brokerPort);
    mqttClient_.setKeepAlive(45);
    mqttClient_.setSocketTimeout(4);

    char clientId[40];
    snprintf(
        clientId,
        sizeof(clientId),
        "%s-%04x",
        deviceId_,
        static_cast<unsigned>(nowMs & 0xFFFFU)
    );

    bool ok = false;
    if (useBootstrap) {
        ok = mqttClient_.connect(clientId, FACTORY_MQTT_USER, FACTORY_MQTT_PASS);
        if (ok) {
            connectedAsBootstrap_ = true;
            cloudRetryDelayMs_    = 5000UL;
            mqttClient_.subscribe(topicProvision_);
            Serial.printf("Cloud bootstrap MQTT connected (%s:%u id=%s)\n",
                          brokerHost,
                          static_cast<unsigned>(brokerPort),
                          deviceId_);
        }
    } else {
        const char* u = (cloudUser_[0] != '\0') ? cloudUser_ : nullptr;
        const char* p = (cloudPass_[0] != '\0') ? cloudPass_ : nullptr;
        ok = mqttClient_.connect(clientId, u, p, topicOnline_, 0, true, "0");
        if (ok) {
            connectedAsBootstrap_ = false;
            cloudRetryDelayMs_    = 5000UL;
            if (pendingClearProvisionRetain_) {
                mqttClient_.publish(topicProvision_, "", true);
                pendingClearProvisionRetain_ = false;
            }
            mqttClient_.publish(topicOnline_, "1", true);
            mqttClient_.subscribe(topicCmd_);
            publishCloudStatus(nowMs);
            Serial.printf("Cloud MQTT connected (%s:%u id=%s)\n",
                          brokerHost,
                          static_cast<unsigned>(brokerPort),
                          deviceId_);
        }
    }

    if (!ok) {
        Serial.printf("Cloud MQTT connect failed (rc=%d), retry in %lus\n",
                      mqttClient_.state(),
                      static_cast<unsigned long>(cloudRetryDelayMs_ / 1000UL));
        nextCloudRetryMs_ = nowMs + cloudRetryDelayMs_;
        if (cloudRetryDelayMs_ < 60000UL) {
            cloudRetryDelayMs_ *= 2UL;
            if (cloudRetryDelayMs_ > 60000UL) cloudRetryDelayMs_ = 60000UL;
        }
    }
}

void WebPortal::handleCloudGet() {
    char json[320];
    snprintf(
        json,
        sizeof(json),
        "{\"enabled\":%s,\"connected\":%s,\"host\":\"%s\",\"port\":%u,"
        "\"user\":\"%s\",\"hasPass\":%s,\"deviceId\":\"%s\"}",
        cloudEnabled_ ? "true" : "false",
        mqttClient_.connected() ? "true" : "false",
        cloudHost_,
        static_cast<unsigned>(cloudPort_),
        cloudUser_,
        (cloudPass_[0] != '\0') ? "true" : "false",
        deviceId_
    );
    server_.send(200, "application/json", json);
}

void WebPortal::handleCloudSave() {
    if (server_.hasArg("enabled")) {
        cloudEnabled_ = (server_.arg("enabled").toInt() != 0);
        prefs_.putBool("cldOn", cloudEnabled_);
    }
    if (server_.hasArg("host")) {
        String h = server_.arg("host");
        h.trim();
        sanitizeName(h, cloudHost_, sizeof(cloudHost_));
        prefs_.putString("cldHost", cloudHost_);
    }
    if (server_.hasArg("port")) {
        long p = server_.arg("port").toInt();
        if (p < 1 || p > 65535) p = 8883;
        cloudPort_ = static_cast<uint16_t>(p);
        prefs_.putUShort("cldPort", cloudPort_);
    }
    if (server_.hasArg("user")) {
        String u = server_.arg("user");
        u.trim();
        sanitizeName(u, cloudUser_, sizeof(cloudUser_));
        prefs_.putString("cldUser", cloudUser_);
    }
    if (server_.hasArg("clearPass") && server_.arg("clearPass") == "1") {
        cloudPass_[0] = '\0';
        prefs_.putString("cldPass", "");
    } else if (server_.hasArg("pass")) {
        String pw = server_.arg("pass");
        if (pw.length() > 0) {
            size_t pLen = pw.length();
            if (pLen >= sizeof(cloudPass_)) pLen = sizeof(cloudPass_) - 1;
            memcpy(cloudPass_, pw.c_str(), pLen);
            cloudPass_[pLen] = '\0';
            prefs_.putString("cldPass", cloudPass_);
        }
    }
    if (server_.hasArg("deviceId")) {
        String did = server_.arg("deviceId");
        did.trim();
        char tmpId[28];
        sanitizeToken(did, tmpId, sizeof(tmpId));
        if (tmpId[0] != '\0') {
            memcpy(deviceId_, tmpId, sizeof(deviceId_));
            prefs_.putString("cldId", deviceId_);
            rebuildCloudTopics();
        }
    }

    if (mqttClient_.connected()) {
        if (!connectedAsBootstrap_) {
            mqttClient_.publish(topicOnline_, "0", true);
        }
        mqttClient_.disconnect();
    }
    connectedAsBootstrap_ = false;
    awaitProvision_       = (cloudUser_[0] == '\0' && cloudEnabled_ && FACTORY_MQTT_PASS[0] != '\0');
    tlsClient_.stop();
    nextCloudRetryMs_  = millis() + 400UL;
    cloudRetryDelayMs_ = 5000UL;
    server_.send(200, "text/plain", "ok");
}

void WebPortal::handleCloudReset() {
    if (mqttClient_.connected()) {
        if (!connectedAsBootstrap_) {
            mqttClient_.publish(topicOnline_, "0", true);
        }
        mqttClient_.disconnect();
    }
    connectedAsBootstrap_        = false;
    pendingClearProvisionRetain_ = false;
    cloudUser_[0]                = '\0';
    cloudPass_[0]                = '\0';
    strncpy(cloudHost_, FACTORY_MQTT_HOST, sizeof(cloudHost_) - 1);
    cloudHost_[sizeof(cloudHost_) - 1] = '\0';
    cloudPort_    = FACTORY_MQTT_PORT;
    cloudEnabled_ = false;

    prefs_.remove("cldUser");
    prefs_.remove("cldPass");
    prefs_.putString("cldHost", cloudHost_);
    prefs_.putUShort("cldPort", cloudPort_);
    prefs_.putBool("cldOn", false);

    awaitProvision_    = false;
    tlsClient_.stop();
    nextCloudRetryMs_  = 0;
    cloudRetryDelayMs_ = 5000UL;

    engine_.showBannerText("CLOUD RESET!", 2000);
    server_.sendHeader("Connection", "close");
    server_.send(200, "text/plain", "cloud reset");
}

void WebPortal::handleProvisionInfo() {
    if (!isApMode_) {
        server_.send(403, "text/plain", "ap only");
        return;
    }
    char json[256];
    snprintf(
        json,
        sizeof(json),
        "{\"device_id\":\"%s\",\"claim_code\":\"%s\",\"cloud_host\":\"%s\",\"cloud_port\":%u,\"provisioned\":%s}",
        deviceId_,
        claimCode_,
        FACTORY_MQTT_HOST,
        static_cast<unsigned>(FACTORY_MQTT_PORT),
        (cloudUser_[0] != '\0') ? "true" : "false"
    );
    server_.sendHeader("Connection", "close");
    server_.send(200, "application/json", json);
}

void WebPortal::handleWifiSave() {
    String ssid = server_.arg("ssid");
    String pass = server_.arg("pass");
    ssid.trim();
    if (!addOrUpdateWifiSlot(ssid, pass)) {
        server_.send(400, "text/plain", "empty ssid");
        return;
    }
    prefs_.putString("wPref", ssid);
    prefs_.putBool("wifiOn", true);
    {
        Preferences tutPrefs;
        if (tutPrefs.begin("mochitut", false)) {
            tutPrefs.putBool("done", true);
            tutPrefs.end();
        }
    }
    server_.sendHeader("Connection", "close");
    server_.send(200, "text/plain", "saved, rebooting");
    rebootAtMs_ = millis() + 800UL;
}

void WebPortal::handleWifiReset() {
    prefs_.remove("ssid");
    prefs_.remove("pass");
    prefs_.remove("wPref");
    for (uint8_t i = 0; i < MAX_WIFI_SLOTS; ++i) {
        char sk[6], pk[6];
        snprintf(sk, sizeof(sk), "w%us", static_cast<unsigned>(i));
        snprintf(pk, sizeof(pk), "w%up", static_cast<unsigned>(i));
        prefs_.remove(sk);
        prefs_.remove(pk);
    }
    prefs_.putBool("wifiOn", true);
    server_.sendHeader("Connection", "close");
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

void WebPortal::handleWifiScan() {
    // Enable STA side temporarily while keeping SoftAP + phone HTTP alive
    if (isApMode_ && WiFi.getMode() == WIFI_AP) {
        WiFi.mode(WIFI_AP_STA);
        delay(150);
    }

    int nFound = WiFi.scanNetworks(false, false);

    struct ScanEntry {
        char ssid[36];
        int  rssi;
        bool open;
    };
    constexpr uint8_t MAX_SCAN = 12;
    ScanEntry entries[MAX_SCAN];
    uint8_t   count = 0;

    for (int i = 0; i < nFound; ++i) {
        String raw = WiFi.SSID(i);
        raw.trim();
        if (raw.length() == 0) continue;

        char safe[36];
        sanitizeName(raw, safe, sizeof(safe));
        if (safe[0] == '\0') continue;

        int  rssi = WiFi.RSSI(i);
        bool open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);

        int8_t dup = -1;
        for (uint8_t j = 0; j < count; ++j) {
            if (strcmp(entries[j].ssid, safe) == 0) {
                dup = static_cast<int8_t>(j);
                break;
            }
        }
        if (dup >= 0) {
            if (rssi > entries[dup].rssi) {
                entries[dup].rssi = rssi;
                entries[dup].open = open;
            }
        } else if (count < MAX_SCAN) {
            strncpy(entries[count].ssid, safe, sizeof(entries[count].ssid) - 1);
            entries[count].ssid[sizeof(entries[count].ssid) - 1] = '\0';
            entries[count].rssi = rssi;
            entries[count].open = open;
            ++count;
        } else {
            // Replace weakest entry if stronger
            uint8_t minIdx = 0;
            for (uint8_t j = 1; j < count; ++j) {
                if (entries[j].rssi < entries[minIdx].rssi) minIdx = j;
            }
            if (rssi > entries[minIdx].rssi) {
                strncpy(entries[minIdx].ssid, safe, sizeof(entries[minIdx].ssid) - 1);
                entries[minIdx].ssid[sizeof(entries[minIdx].ssid) - 1] = '\0';
                entries[minIdx].rssi = rssi;
                entries[minIdx].open = open;
            }
        }
    }
    WiFi.scanDelete();

    // Sort strongest RSSI first
    for (uint8_t i = 0; i < count; ++i) {
        for (uint8_t j = static_cast<uint8_t>(i + 1U); j < count; ++j) {
            if (entries[j].rssi > entries[i].rssi) {
                ScanEntry tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }

    String json = "{\"networks\":[";
    for (uint8_t i = 0; i < count; ++i) {
        if (i > 0) json += ',';
        json += "{\"ssid\":\"";
        json += entries[i].ssid;
        json += "\",\"rssi\":";
        json += entries[i].rssi;
        json += ",\"open\":";
        json += entries[i].open ? "true" : "false";
        json += '}';
    }
    json += "]}";
    server_.sendHeader("Connection", "close");
    server_.send(200, "application/json", json);
}

void WebPortal::handleWifiAdd() {
    String ssid = server_.arg("ssid");
    String pass = server_.arg("pass");
    ssid.trim();
    bool reboot = !server_.hasArg("reboot") || (server_.arg("reboot").toInt() != 0);
    if (!addOrUpdateWifiSlot(ssid, pass)) {
        server_.send(400, "text/plain", "empty ssid");
        return;
    }
    prefs_.putString("wPref", ssid);
    prefs_.putBool("wifiOn", true);
    {
        // Mark tutorial done so post-provisioning reboot connects straight to home Wi-Fi
        Preferences tutPrefs;
        if (tutPrefs.begin("mochitut", false)) {
            tutPrefs.putBool("done", true);
            tutPrefs.end();
        }
    }
    if (isApMode_ && cloudUser_[0] == '\0') {
        // Wake bootstrap MQTT on next boot so zero-touch /claim completes automatically
        prefs_.putString("cldHost", FACTORY_MQTT_HOST);
        prefs_.putUShort("cldPort", FACTORY_MQTT_PORT);
        prefs_.putBool("cldOn", true);
    }
    server_.sendHeader("Connection", "close");
    if (isApMode_) {
        char json[280];
        snprintf(
            json,
            sizeof(json),
            "{\"status\":\"ok\",\"device_id\":\"%s\",\"claim_code\":\"%s\",\"cloud_host\":\"%s\",\"cloud_port\":%u,\"provisioned\":%s}",
            deviceId_,
            claimCode_,
            FACTORY_MQTT_HOST,
            static_cast<unsigned>(FACTORY_MQTT_PORT),
            (cloudUser_[0] != '\0') ? "true" : "false"
        );
        server_.send(200, "application/json", json);
    } else {
        server_.send(200, "text/plain", reboot ? "saved, rebooting" : "ok");
    }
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
    otaActive_ = false;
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
        otaActive_    = true;
        otaFailed_    = false;
        otaWritten_   = 0;
        otaLastPct_   = 255;
        otaTotalSize_ = server_.clientContentLength();
        if (mqttClient_.connected()) {
            mqttClient_.disconnect();
        }
        tlsClient_.stop();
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
        otaActive_ = false;
        if (Update.end(true)) {
            Serial.printf("Web OTA Success: %u bytes\n", static_cast<unsigned>(otaWritten_));
        } else {
            otaFailed_ = true;
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        otaActive_ = false;
        otaFailed_ = true;
        Update.abort();
    }
}
#endif
