#include "ClockWeather.h"

#ifdef TARGET_ESP32_C3
#include <Arduino.h>
#include <WiFi.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace {
constexpr uint32_t WEATHER_REFRESH_MS = 900000UL; // 15 minutes

// Lightweight plain HTTP/1.0 GET using WiFiClient (avoids ~185KB mbedTLS/HTTPClient)
bool httpGetPlain(const char* host,
                  const char* path,
                  char* outBuf,
                  size_t outSize,
                  uint16_t timeoutMs) {
    WiFiClient client;
    if (!client.connect(host, 80, timeoutMs)) {
        return false;
    }

    client.print(F("GET "));
    client.print(path);
    client.print(F(" HTTP/1.0\r\nHost: "));
    client.print(host);
    client.print(F("\r\nConnection: close\r\n\r\n"));

    size_t idx = 0;
    uint32_t startMs = millis();
    while ((client.connected() || client.available()) &&
           (millis() - startMs < timeoutMs)) {
        while (client.available() && idx + 1 < outSize) {
            outBuf[idx++] = static_cast<char>(client.read());
        }
        if (idx + 1 >= outSize) break;
        delay(2);
    }
    client.stop();
    outBuf[idx] = '\0';

    const char* body = strstr(outBuf, "\r\n\r\n");
    if (body) {
        body += 4;
        size_t bodyLen = strlen(body);
        memmove(outBuf, body, bodyLen + 1);
    }
    return idx > 0;
}

bool extractFloat(const char* src, const char* key, float& outVal) {
    const char* p = strstr(src, key);
    if (!p) return false;
    p += strlen(key);
    while (*p == ' ' || *p == ':') ++p;
    char* endPtr = nullptr;
    float v = strtof(p, &endPtr);
    if (endPtr == p) return false;
    outVal = v;
    return true;
}

bool extractInt(const char* src, const char* key, int32_t& outVal) {
    const char* p = strstr(src, key);
    if (!p) return false;
    p += strlen(key);
    while (*p == ' ' || *p == ':') ++p;
    char* endPtr = nullptr;
    long v = strtol(p, &endPtr, 10);
    if (endPtr == p) return false;
    outVal = static_cast<int32_t>(v);
    return true;
}

bool extractString(const char* src, const char* key, char* outBuf, size_t maxLen) {
    const char* p = strstr(src, key);
    if (!p) return false;
    p += strlen(key);
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < maxLen) {
        outBuf[i++] = *p++;
    }
    outBuf[i] = '\0';
    return i > 0;
}
} // namespace

ClockWeather::ClockWeather()
    : active_(false),
      geoFetched_(false),
      weatherValid_(false),
      timeConfigured_(false),
      lat_(28.6139f),
      lon_(77.2090f),
      tzOffsetSec_(19800L), // Default IST +05:30 if geo fails
      tempC_(0.0f),
      weatherCode_(0),
      lastWeatherFetchMs_(0) {
    snprintf(city_, sizeof(city_), "LOCAL");
}

void ClockWeather::enter(uint32_t nowMs) {
    active_ = true;

    if (WiFi.status() == WL_CONNECTED) {
        if (!geoFetched_) {
            fetchGeoLocation();
        }
        if (!timeConfigured_) {
            configTime(tzOffsetSec_, 0, "pool.ntp.org", "time.nist.gov");
            timeConfigured_ = true;
        }
        if (!weatherValid_ || (nowMs - lastWeatherFetchMs_ >= WEATHER_REFRESH_MS)) {
            if (fetchWeather()) {
                lastWeatherFetchMs_ = nowMs;
            }
        }
    }
}

void ClockWeather::exit() {
    active_ = false;
}

bool ClockWeather::fetchGeoLocation() {
    char buf[384];
    if (!httpGetPlain("ip-api.com", "/json/?fields=lat,lon,city,offset", buf, sizeof(buf), 2500)) {
        return false;
    }

    float lat = 0.0f, lon = 0.0f;
    int32_t off = tzOffsetSec_;
    if (extractFloat(buf, "\"lat\":", lat) && extractFloat(buf, "\"lon\":", lon)) {
        lat_ = lat;
        lon_ = lon;
        if (extractInt(buf, "\"offset\":", off)) {
            tzOffsetSec_ = off;
        }
        extractString(buf, "\"city\":\"", city_, sizeof(city_));
        geoFetched_ = true;
        return true;
    }
    return false;
}

bool ClockWeather::fetchWeather() {
    char path[96];
    snprintf(path,
             sizeof(path),
             "/v1/forecast?latitude=%.4f&longitude=%.4f&current_weather=true",
             static_cast<double>(lat_),
             static_cast<double>(lon_));

    char buf[768];
    if (!httpGetPlain("api.open-meteo.com", path, buf, sizeof(buf), 3000)) {
        return false;
    }

    const char* cw = strstr(buf, "\"current_weather\":");
    if (!cw) return false;

    float t = 0.0f;
    int32_t wc = 0;
    if (extractFloat(cw, "\"temperature\":", t)) {
        tempC_ = t;
        if (extractInt(cw, "\"weathercode\":", wc)) {
            weatherCode_ = static_cast<int>(wc);
        }
        weatherValid_ = true;
        return true;
    }
    return false;
}

const char* ClockWeather::weatherLabel(int code) const {
    if (code == 0) return "Clear";
    if (code <= 3) return "Cloudy";
    if (code == 45 || code == 48) return "Fog";
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return "Rain";
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "Snow";
    if (code >= 95) return "Storm";
    return "Fair";
}

void ClockWeather::drawWeatherIcon(U8G2& display, int16_t cx, int16_t cy, int code) const {
    display.setDrawColor(1);

    if (code == 0) {
        // Sun
        display.drawDisc(cx, cy, 4);
        display.drawLine(cx, cy - 7, cx, cy - 6);
        display.drawLine(cx, cy + 6, cx, cy + 7);
        display.drawLine(cx - 7, cy, cx - 6, cy);
        display.drawLine(cx + 6, cy, cx + 7, cy);
        display.drawPixel(cx - 5, cy - 5);
        display.drawPixel(cx + 5, cy - 5);
        display.drawPixel(cx - 5, cy + 5);
        display.drawPixel(cx + 5, cy + 5);
        return;
    }

    if (code == 1 || code == 2) {
        // Partly cloudy: tiny sun + cloud
        display.drawCircle(cx - 4, cy - 3, 3);
        display.drawDisc(cx + 1, cy, 3);
        display.drawDisc(cx + 5, cy + 1, 2);
        display.drawRBox(cx - 3, cy + 1, 11, 4, 2);
        return;
    }

    if (code == 45 || code == 48) {
        // Fog lines
        display.drawLine(cx - 6, cy - 3, cx + 6, cy - 3);
        display.drawLine(cx - 7, cy, cx + 5, cy);
        display.drawLine(cx - 5, cy + 3, cx + 7, cy + 3);
        return;
    }

    // Cloud base for Cloudy / Rain / Snow / Storm
    display.drawDisc(cx - 2, cy - 1, 3);
    display.drawDisc(cx + 3, cy - 2, 4);
    display.drawRBox(cx - 6, cy - 1, 14, 5, 2);

    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
        // Raindrops
        display.drawLine(cx - 3, cy + 5, cx - 4, cy + 7);
        display.drawLine(cx + 1, cy + 5, cx, cy + 7);
        display.drawLine(cx + 5, cy + 5, cx + 4, cy + 7);
    } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
        // Snowflakes
        display.drawPixel(cx - 3, cy + 6);
        display.drawPixel(cx + 1, cy + 7);
        display.drawPixel(cx + 5, cy + 6);
    } else if (code >= 95) {
        // Lightning bolt
        display.drawLine(cx + 1, cy + 4, cx - 1, cy + 6);
        display.drawLine(cx - 1, cy + 6, cx + 2, cy + 6);
        display.drawLine(cx + 2, cy + 6, cx, cy + 8);
    }
}

void ClockWeather::updateAndRender(U8G2& display, uint32_t nowMs) {
    if (!active_) return;

    if (WiFi.status() == WL_CONNECTED &&
        (!weatherValid_ || (nowMs - lastWeatherFetchMs_ >= WEATHER_REFRESH_MS))) {
        if (fetchWeather()) {
            lastWeatherFetchMs_ = nowMs;
        }
    }

    display.clearBuffer();
    display.setDrawColor(1);

    // Top bar: date + city
    struct tm tmInfo;
    bool hasTime = getLocalTime(&tmInfo, 5);

    display.setFont(u8g2_font_5x7_tf);
    if (hasTime) {
        static const char* DAYS[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        static const char* MONS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        char dateBuf[16];
        snprintf(dateBuf, sizeof(dateBuf), "%s %s %d",
                 DAYS[tmInfo.tm_wday % 7], MONS[tmInfo.tm_mon % 12], tmInfo.tm_mday);
        display.drawStr(2, 8, dateBuf);
    } else {
        display.drawStr(2, 8, "SYNC TIME...");
    }

    const char* rightLoc = (WiFi.status() == WL_CONNECTED) ? city_ : "NO NET";
    int16_t locW = static_cast<int16_t>(strlen(rightLoc) * 5);
    display.drawStr(SCREEN_WIDTH - 2 - locW, 8, rightLoc);
    display.drawLine(0, 11, SCREEN_WIDTH - 1, 11);

    // Left panel: Big clock HH:MM + :SS
    if (hasTime) {
        char hm[8];
        char sec[6];
        snprintf(hm, sizeof(hm), "%02d:%02d", tmInfo.tm_hour, tmInfo.tm_min);
        snprintf(sec, sizeof(sec), ":%02d", tmInfo.tm_sec);
        display.setFont(u8g2_font_logisoso24_tn);
        display.drawStr(2, 43, hm);
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(66, 43, sec);
    } else {
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(8, 36, "--:--");
    }

    // Vertical divider
    display.drawLine(82, 14, 82, 52);

    // Right panel: Weather icon + temp + label
    if (weatherValid_) {
        drawWeatherIcon(display, 105, 22, weatherCode_);
        char tempBuf[10];
        snprintf(tempBuf, sizeof(tempBuf), "%dC", static_cast<int>(lroundf(tempC_)));
        display.setFont(u8g2_font_6x10_tf);
        int16_t tw = static_cast<int16_t>(strlen(tempBuf) * 6);
        display.drawStr(84 + (44 - tw) / 2, 41, tempBuf);

        const char* lbl = weatherLabel(weatherCode_);
        display.setFont(u8g2_font_5x7_tf);
        int16_t lw = static_cast<int16_t>(strlen(lbl) * 5);
        display.drawStr(84 + (44 - lw) / 2, 50, lbl);
    } else {
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(87, 34, "NO DATA");
    }

    // Bottom bar
    display.drawLine(0, 53, SCREEN_WIDTH - 1, 53);
    display.setFont(u8g2_font_5x7_tf);
    display.drawStr(36, 62, "TAP TO EXIT");

    display.sendBuffer();
}
#endif
