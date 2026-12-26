#pragma once
#include <stdint.h>
#include <Arduino.h>

// ISO/IEC 18004 QR Code Version 3-L (29x29), Mask 4, ECC-L, Format 0x662F
// Payload: WIFI:T:WPA;S:MochiBot-Setup;P:mochibot;;
// Verified: ISO table format match, dark module (21,8)=1, alignment, timing, RS syndrome=0, decode roundtrip=OK
constexpr uint8_t WIFI_QR_SIZE = 29;

const uint32_t WIFI_QR_ROWS[WIFI_QR_SIZE] PROGMEM = {
    0x1FDD727FUL,
    0x105C0E41UL,
    0x17565D5DUL,
    0x175AF65DUL,
    0x1740B55DUL,
    0x10539341UL,
    0x1FD5557FUL,
    0x00093D00UL,
    0x19C26A2FUL,
    0x071D30D8UL,
    0x0D43BD99UL,
    0x0A167BA2UL,
    0x004569B2UL,
    0x15883038UL,
    0x1374AC15UL,
    0x06355E79UL,
    0x0F6ECBA5UL,
    0x18197254UL,
    0x036BE901UL,
    0x04BE8820UL,
    0x1ADDADF2UL,
    0x0018FB1AUL,
    0x1FCC2355UL,
    0x10516F1BUL,
    0x175AE3F5UL,
    0x174D3395UL,
    0x174BF98FUL,
    0x105699EBUL,
    0x1FD1BDD6UL
};

inline bool wifiQrModule(uint8_t x, uint8_t y) {
    if (x >= WIFI_QR_SIZE || y >= WIFI_QR_SIZE) return false;
    uint32_t row = pgm_read_dword(&WIFI_QR_ROWS[y]);
    return ((row >> (WIFI_QR_SIZE - 1U - x)) & 1UL) != 0UL;
}
