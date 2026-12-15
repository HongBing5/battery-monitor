#pragma once
// Pure protocol decoding for the HECATE G3M PRO 2.4 GHz receiver (VID 320F, PID 706E / 706B).
// Kept free of HID/Windows headers so it can be unit-tested with captured frames.
#include <cstddef>
#include <cstdint>

#include <vector>

namespace hecate_g3m {

constexpr std::uint8_t kReportId = 0x04;
constexpr std::uint8_t kCmd = 0x1A;
constexpr std::uint8_t kSubCmd = 0x06;
constexpr std::size_t kReportLen = 64;

struct Reading {
    int percent = -1;
    bool charging = false;
};

// The dongle also echoes the request checksum 0x20 in reply[1..2], so accept that as well as the
// running checksum over reply[3..63].
inline bool Decode(const std::vector<std::uint8_t>& r, Reading& out) {
    if (r.size() < kReportLen) return false;
    if (r[0] != kReportId || r[3] != kCmd || r[4] != kSubCmd) return false;
    if (r[5] || r[6] || r[7]) return false;
    if (r[8] > 100) return false;
    unsigned sum = 0;
    for (std::size_t i = 3; i < kReportLen; i++) sum += r[i];
    unsigned checksum = r[1] | ((unsigned)r[2] << 8);
    if (checksum != 0x20 && checksum != (sum & 0xFFFF)) return false;
    out.percent = r[8];
    out.charging = r[9] == 1 || r[9] == 2;
    return true;
}

inline std::vector<std::uint8_t> Request() {
    std::vector<std::uint8_t> req(kReportLen, 0);
    req[0] = kReportId;
    req[1] = 0x20;  // request checksum, echoed by the dongle
    req[3] = kCmd;
    req[4] = kSubCmd;
    return req;
}

}  // namespace hecate_g3m
