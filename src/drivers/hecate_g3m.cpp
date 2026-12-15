// HECATE (Edifier) G3M PRO gaming mouse on its 2.4 GHz receiver, VID 320F PID 706E / 706B.
//
// Unlike the older G5M PRO (35BB, Kysona protocol in kysona.cpp), the G3M PRO uses an Evision
// 2.4 GHz dongle sharing VID 320F with the ATK keyboards, but a different report: a 64-byte vendor
// collection on usage page FF1C usage 0092. Decoding lives in hecate_g3m_protocol.h.
//
// Protocol and ids from the real-hardware-verified implementation in
// github.com/FallnAnge1/wireless-battery-panel (Receiver.IsG3mInterface / ParseG3m / ReadG3m, src/Hi98Battery.cs).
#include "drivers.h"

#include <algorithm>

#include "hecate_g3m_protocol.h"

namespace {

constexpr USHORT kVid = 0x320F;
constexpr USHORT kPid706E = 0x706E, kPid706B = 0x706B;

bool IsG3m(USHORT vid, USHORT pid) {
    return vid == kVid && (pid == kPid706E || pid == kPid706B);
}

// The battery channel is FF1C:0092 with 64-byte in/out reports.
bool IsBatteryColl(const HidColl& c) {
    return c.page() == 0xFF1C && c.usage() == 0x0092 && c.inLen() >= 64 && c.outLen() >= 64;
}

}  // namespace

void PollHecateG3m(PollContext& ctx) {
    for (auto [vid, pid] : ctx.Products(kVid)) {
        if (!IsG3m(vid, pid) || ctx.IsClaimed(vid, pid)) continue;
        for (const HidColl* c : ctx.Find(vid, pid, IsBatteryColl)) {
            HidDev d;
            if (!d.Open(*c)) continue;
            std::vector<BYTE> req = hecate_g3m::Request();
            d.Flush();
            if (!d.Write(req)) continue;
            std::vector<BYTE> r;
            hecate_g3m::Reading reading;
            bool answered = false;
            ULONGLONG end = GetTickCount64() + 1200;
            while ((LONGLONG)end - (LONGLONG)GetTickCount64() > 0) {
                int left = (int)((LONGLONG)end - (LONGLONG)GetTickCount64());
                if (d.Read(r, std::min(left, 300)) < (int)hecate_g3m::kReportLen) continue;
                if (hecate_g3m::Decode(r, reading)) { answered = true; break; }
            }
            if (!answered) continue;  // asleep / off: leave out; grace keeps the last value

            DeviceStatus s;
            s.key = L"hecate_g3m:" + Hex4(vid) + L":" + Hex4(pid);
            s.name = L"HECATE G3M PRO";
            s.kind = DeviceKind::Mouse;
            s.via = L"2.4 GHz receiver";
            s.percent = reading.percent;
            s.charging = reading.charging;
            s.graceSec = 1800;
            s.vid = vid;
            ctx.Add(s, vid, pid);
            break;
        }
    }
}
