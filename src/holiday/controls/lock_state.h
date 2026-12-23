#pragma once

#include <stddef.h>
#include <stdint.h>

// Persistent lock state: the animation lock (and which animation is held) and the hue lock
// (and the frozen hue of each channel).
//
// Stored as one fixed 16-byte record (little-endian):
//   [0..3]   magic       "LOCK" (0x4C4F434B)
//   [4]      version     2
//   [5]      animLocked  0 or 1
//   [6]      anim        held animation id, 0 .. animCount-1; 0 when not animLocked
//   [7]      hueLocked   0 or 1
//   [8..11]  hue[0..3]   frozen hue of each channel; all 0 when not hueLocked
//   [12..15] CRC-32 of bytes 0..11
//
// encode() always writes the canonical form (unused fields zero). decode() validates
// everything, including that canonical form, before the state is used; anything wrong yields
// an error and the caller falls back to "unlocked, normal cycling".
// Pure logic with no hardware dependencies, so it is tested on the host.

namespace lockstate {

constexpr size_t   HUE_SLOTS = 4;
constexpr size_t   RECORD_SIZE = 16;
constexpr uint32_t MAGIC = 0x4C4F434BUL;
constexpr uint8_t  VERSION = 2;

struct State {
    bool    animLocked;
    uint8_t anim;
    bool    hueLocked;
    uint8_t hue[HUE_SLOTS];
};

inline bool same(const State& a, const State& b) {
    if (a.animLocked != b.animLocked || a.hueLocked != b.hueLocked) return false;
    if (a.animLocked && a.anim != b.anim) return false;
    if (a.hueLocked)
        for (size_t i = 0; i < HUE_SLOTS; i++) if (a.hue[i] != b.hue[i]) return false;
    return true;
}

enum class Result : uint8_t { OK, BAD_SIZE, BAD_MAGIC, BAD_VERSION, BAD_CRC, BAD_VALUE };

inline const char* describe(Result r) {
    switch (r) {
    case Result::OK:          return "ok";
    case Result::BAD_SIZE:    return "wrong size";
    case Result::BAD_MAGIC:   return "bad magic";
    case Result::BAD_VERSION: return "unknown version";
    case Result::BAD_CRC:     return "CRC mismatch";
    default:                  return "value out of range";
    }
}

// CRC-32 (IEEE 802.3, reflected, same as zlib)
inline uint32_t crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFUL;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320UL & (0UL - (crc & 1UL)));
    }
    return ~crc;
}

inline void put32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
inline uint32_t get32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Write the canonical record into out[RECORD_SIZE]
inline void encode(const State& s, uint8_t* out) {
    put32(out, MAGIC);
    out[4] = VERSION;
    out[5] = s.animLocked ? 1 : 0;
    out[6] = s.animLocked ? s.anim : 0;
    out[7] = s.hueLocked ? 1 : 0;
    for (size_t i = 0; i < HUE_SLOTS; i++) out[8 + i] = s.hueLocked ? s.hue[i] : 0;
    put32(out + 12, crc32(out, 12));
}

// Validate and parse. `out` is only written when the result is OK.
inline Result decode(const uint8_t* buf, size_t len, uint8_t animCount, State& out) {
    if (buf == nullptr || len != RECORD_SIZE) return Result::BAD_SIZE;
    if (get32(buf) != MAGIC)                  return Result::BAD_MAGIC;
    if (buf[4] != VERSION)                    return Result::BAD_VERSION;
    if (get32(buf + 12) != crc32(buf, 12))    return Result::BAD_CRC;
    if (buf[5] > 1 || buf[7] > 1)             return Result::BAD_VALUE;
    if (buf[6] >= animCount)                  return Result::BAD_VALUE;
    if (buf[5] == 0 && buf[6] != 0)           return Result::BAD_VALUE;   // unused field must be zero
    if (buf[7] == 0)
        for (size_t i = 0; i < HUE_SLOTS; i++) if (buf[8 + i] != 0) return Result::BAD_VALUE;
    out.animLocked = buf[5] == 1;
    out.anim = buf[6];
    out.hueLocked = buf[7] == 1;
    for (size_t i = 0; i < HUE_SLOTS; i++) out.hue[i] = buf[8 + i];
    return Result::OK;
}

}  // namespace lockstate
