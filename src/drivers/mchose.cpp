// MCHOSE wireless mice on the 2.4 GHz receiver or USB cable (VID 5253): L7 / L7 Pro / L7 Ultra,
// M7 / M7 Ultra, A7 / A7 Ultra, K7 (the receiver PID is 1020 for several of them, so the model is
// not told apart by PID; the product string is used for the name). The same protocol also runs on
// Realtek ODM dongles: A5 V2 Ultra receiver 3837:100C (verified on real hardware), and the A5 V2
// Ultra's 41E4:1101 / 1102 USB identity. Other products on these vendor ids are not probed.
//   request: feature report id 0x12 (or 0x11 on receivers that only expose the short report),
//            payload [06 00 00 ...] with EVERY payload byte inverted (^ 0xFF), padding included
//   reply:   the same report read back: [12][F9 = 06 ^ FF][payload, inverted]
//            payload = vid:u16 (5253; 41E4 or 3837 on Realtek dongles), model:u16, firmware:u32,
//            flags:u8 (09 on the receiver, 00 on the cable), level:u8, charging:u8
// The receiver only has a value while the mouse itself is awake: asleep, it still echoes the
// command but with an all-zero payload, so that is reported as "asleep" (the last value is kept).
// The request must be sent again for every read attempt; reading again without asking returns
// the request itself.
// Protocol: github.com/alexfrih/mchose-linux (PROTOCOL.md, recovered from MCHOSE's M HUB driver),
// confirmed on a real MCHOSE L7 Ultra (5253:1020, receiver) and MCHOSE A5 V2 Ultra (3837:100C,
// receiver, level verified against the vendor software). Short-report fallback and the A5 V2
// Ultra 41E4 identities follow the upstream Wireless-Device-Battery-Monitor driver.
#include "drivers.h"

namespace {

const USHORT kVid = 0x5253;
const USHORT kVidRealtek = 0x3837;
const USHORT kCableVid = 0x41E4;
// Explicit ids keep keyboards and the G3 V2 on the same vendor id out of this protocol.
const USHORT kRealtekPids[] = { 0x100C, 0x100B, 0x100A, 0x1009, 0x1001, 0x1012 };
const USHORT kA5CablePids[] = { 0x1101, 0x1102 };
constexpr USHORT kA5Receiver = 0x100C;
const BYTE kCmdStatus = 0x06;
const BYTE kReports[] = { 0x12, 0x11 };

// Returns 1 for a status reply, 0 for a valid echo with an empty payload (mouse asleep), -1 otherwise.
int ParseStatus(const std::vector<BYTE>& r, BYTE report, USHORT vid, int& level, int& charging, int& flags) {
    if (r.size() < 13 || r[0] != report || r[1] != (kCmdStatus ^ 0xFF)) return -1;
    BYTE p[11];
    for (int i = 0; i < 11; i++) p[i] = r[2 + i] ^ 0xFF;
    bool allZero = true;
    for (BYTE b : p)
        if (b) allZero = false;
    if (allZero) return 0;
    const USHORT pairedVid = (USHORT)(p[0] | (p[1] << 8));
    const bool expected = pairedVid == vid ||
                          (vid == kVidRealtek && pairedVid == kCableVid) ||
                          (vid == kVid && pairedVid == kVidRealtek);  // L7 Ultra+ on 5253:1020
    if (!expected) return -1;
    level = p[9];
    charging = p[10];
    flags = p[8];
    return level <= 100 ? 1 : -1;
}

void PollProduct(PollContext& ctx, USHORT vid, USHORT pid) {
    const bool a5Cable = vid == kCableVid;
    for (const HidColl* c : ctx.Find(vid, pid, [](const HidColl& c) {
             return c.page() == 0xFF01 && c.usage() == 0x0001 && c.featLen() >= 21;
         })) {
        // 41E4 is shared by other MCHOSE products. Only the exact A5 V2 Ultra name is safe to probe.
        if (a5Cable && HidProduct(*c) != L"MCHOSE A5 V2 Ultra") continue;
        HidDev d;
        if (!d.OpenFeatureOnly(*c)) continue;
        int state = -1, level = 0, charging = 0, flags = 0;
        for (BYTE report : kReports) {
            std::vector<BYTE> req(c->featLen(), 0xFF);  // inverted zero padding
            req[0] = report;
            req[1] = kCmdStatus ^ 0xFF;
            for (int attempt = 0; attempt < 5 && state != 1; attempt++) {
                if (attempt) Sleep(100);
                std::vector<BYTE> r;
                if (!d.SetFeature(req)) break;
                Sleep(120);
                if (!d.GetFeature(report, r)) continue;
                int st = ParseStatus(r, report, vid, level, charging, flags);
                if (st > state) state = st;
            }
            if (state == 1 || (!a5Cable && state == 0)) break;
        }
        if (state < 0 || (a5Cable && state == 0)) continue;  // not answering this protocol
        DeviceStatus s;
        s.key = L"mchose:" + Hex4(a5Cable ? kA5Receiver : pid);
        s.name = HidProduct(*c);
        if (s.name.empty()) s.name = L"MCHOSE mouse";
        s.kind = DeviceKind::Mouse;
        if (state == 1) {
            s.percent = Clamp100(level);
            s.charging = charging != 0;
            s.via = a5Cable || (flags == 0 && charging) ? L"USB cable" : L"2.4 GHz receiver";
        } else {
            s.asleep = true;
            s.via = L"2.4 GHz receiver";
        }
        ctx.Add(s, vid, pid);
        break;
    }
}

}  // namespace

void PollMchose(PollContext& ctx) {
    for (auto [vid, pid] : ctx.Products(kVid)) {
        PollProduct(ctx, vid, pid);
    }
    for (USHORT pid : kA5CablePids) {
        if (ctx.IsClaimed(kCableVid, pid)) continue;
        PollProduct(ctx, kCableVid, pid);
        if (ctx.IsClaimed(kCableVid, pid)) ctx.Claim(kVidRealtek, kA5Receiver);
    }
    for (USHORT pid : kRealtekPids) {
        if (ctx.IsClaimed(kVidRealtek, pid)) continue;
        PollProduct(ctx, kVidRealtek, pid);
    }
}
