// MCHOSE V9 Pro (not V9 Pro 2) 2.4 GHz headset, receiver 291D:385D.
// Protocol documented by evren-oct/vigil-watt (MIT) and yss161/MCHOSE-AutoSwitch (MIT):
//   collection FF90:0001, input/output reports exactly 64 bytes, report id 0x55
//   query:  [55][65][01][00 ...]
//   reply:  [55][65][percent][state][00 ...]
// The receiver does not push battery reports until queried. Zero means the headset is off or
// asleep; the state byte is not calibrated, so charging is deliberately left unknown.
#include "drivers.h"

namespace {

constexpr USHORT kVid = 0x291D;
constexpr USHORT kPid = 0x385D;
constexpr BYTE kReport = 0x55;
constexpr BYTE kOp = 0x65;
constexpr int kReportLen = 64;

enum class Reply { None, Off, Level };

bool IsBatteryCollection(const HidColl& c) {
    if (c.page() != 0xFF90 || c.usage() != 0x0001 || c.inLen() != kReportLen || c.outLen() != kReportLen) return false;
    // The receiver exposes several collections; only MI_00/col05 carries battery reports.
    std::wstring path = c.path;
    for (wchar_t& ch : path) if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch + (L'a' - L'A'));
    return path.find(L"&col05#") != std::wstring::npos;
}

Reply ParseBattery(const std::vector<BYTE>& r, int& percent) {
    if (r.size() != kReportLen || r[0] != kReport || r[1] != kOp) return Reply::None;
    if (r[2] == 0) return Reply::Off;
    if (r[2] > 100) return Reply::None;
    percent = r[2];
    return Reply::Level;
}

Reply Query(const HidColl& c, int& percent) {
    HidDev d;
    if (!d.Open(c)) return Reply::None;
    d.Flush();
    std::vector<BYTE> req(kReportLen, 0);
    req[0] = kReport;
    req[1] = kOp;
    req[2] = 0x01;
    for (int attempt = 0; attempt < 3; attempt++) {
        if (attempt) Sleep(100);
        if (!d.Write(req)) continue;
        ULONGLONG end = GetTickCount64() + 750;
        std::vector<BYTE> r;
        while ((LONGLONG)end - (LONGLONG)GetTickCount64() > 0) {
            int left = (int)((LONGLONG)end - (LONGLONG)GetTickCount64());
            if (d.Read(r, left) < 0) break;
            if (r == req) continue;  // some receivers echo the query; it is not a 1% reply
            Reply got = ParseBattery(r, percent);
            if (got != Reply::None) return got;
        }
    }
    return Reply::None;
}

}  // namespace

void PollMchoseV9Pro(PollContext& ctx) {
    if (ctx.IsClaimed(kVid, kPid)) return;
    for (const HidColl* c : ctx.Find(kVid, kPid, IsBatteryCollection)) {
        int percent = -1;
        Reply got = Query(*c, percent);
        if (got == Reply::None) continue;
        DeviceStatus s;
        s.key = L"mchose:v9pro";
        s.name = L"MCHOSE V9 Pro";
        s.kind = DeviceKind::Headset;
        s.via = L"2.4 GHz receiver";
        s.graceSec = 1800;
        if (got == Reply::Level) s.percent = percent;
        else s.asleep = true;
        ctx.Add(s, kVid, kPid);
        break;
    }
}
