#pragma once
#include <stdint.h>
#include <U8g2lib.h>
#include "Config.h"
#include "Types.h"

#ifdef TARGET_ESP32_C3
class ClockWeather {
public:
    ClockWeather();

    void enter(uint32_t nowMs);
    void exit();
    bool isActive() const { return active_; }

    void updateAndRender(U8G2& display, uint32_t nowMs);

private:
    bool     active_;
    bool     geoFetched_;
    bool     weatherValid_;
    bool     timeConfigured_;
    float    lat_;
    float    lon_;
    int32_t  tzOffsetSec_;
    char     city_[16];
    float    tempC_;
    int      weatherCode_;
    uint32_t lastWeatherFetchMs_;

    bool fetchGeoLocation();
    bool fetchWeather();
    void drawWeatherIcon(U8G2& display, int16_t cx, int16_t cy, int code) const;
    const char* weatherLabel(int code) const;
};
#endif
