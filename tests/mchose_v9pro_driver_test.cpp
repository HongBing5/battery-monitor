// Exercise the production MCHOSE V9 Pro driver with simulated input reports; no hardware access.
#include "../src/drivers/drivers.h"

#include <cassert>
#include <cstdio>

namespace {
std::vector<std::vector<BYTE>> pending;
int opens = 0, writes = 0;

HidColl Collection(USHORT page = 0xFF90, USHORT inLen = 64, USHORT outLen = 64) {
    HidColl c;
    c.path = L"\\\\?\\usb#vid_291d&pid_385d&mi_00&col05#battery";
    c.vid = 0x291D;
    c.pid = 0x385D;
    c.caps.UsagePage = page;
    c.caps.Usage = 0x0001;
    c.caps.InputReportByteLength = inLen;
    c.caps.OutputReportByteLength = outLen;
    return c;
}

std::vector<BYTE> Battery(int percent, BYTE state = 2) {
    std::vector<BYTE> r(64, 0);
    r[0] = 0x55;
    r[1] = 0x65;
    r[2] = (BYTE)percent;
    r[3] = state;
    return r;
}

PollContext Poll(const HidColl& c, std::vector<std::vector<BYTE>> replies) {
    pending = std::move(replies);
    opens = writes = 0;
    PollContext ctx;
    ctx.colls = { c };
    PollMchoseV9Pro(ctx);
    return ctx;
}
}  // namespace

bool HidDev::Open(const HidColl& c) {
    c_ = c;
    h_ = reinterpret_cast<HANDLE>(1);
    ++opens;
    return true;
}
void HidDev::Close() { h_ = INVALID_HANDLE_VALUE; }
void HidDev::Flush() {}
bool HidDev::Write(const std::vector<BYTE>& data, int) {
    ++writes;
    assert(data.size() == 64);
    assert(data[0] == 0x55 && data[1] == 0x65 && data[2] == 0x01);
    for (size_t i = 3; i < data.size(); i++) assert(data[i] == 0);
    return true;
}
int HidDev::Read(std::vector<BYTE>& out, int timeoutMs) {
    assert(timeoutMs > 0 && timeoutMs <= 750);
    if (pending.empty()) return -1;
    out = pending.front();
    pending.erase(pending.begin());
    return (int)out.size();
}
std::wstring HidProduct(const HidColl&) { return L"MCHOSE V9 Pro"; }

int main() {
    auto ctx = Poll(Collection(), { Battery(67) });
    assert(ctx.out.size() == 1 && ctx.IsClaimed(0x291D, 0x385D));
    const auto& s = ctx.out[0];
    assert(s.percent == 67 && !s.charging && !s.asleep);
    assert(s.name == L"MCHOSE V9 Pro" && s.key == L"mchose:v9pro");
    assert(s.kind == DeviceKind::Headset && s.via == L"2.4 GHz receiver" && s.graceSec == 1800);
    assert(opens == 1 && writes == 1);

    // The query echo must not be mistaken for a 1% reply.
    ctx = Poll(Collection(), { Battery(1, 0), Battery(54) });
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 54 && writes == 1);

    // Zero is the off/asleep placeholder, not an empty battery.
    ctx = Poll(Collection(), { Battery(0, 1) });
    assert(ctx.out.size() == 1 && ctx.out[0].asleep && ctx.out[0].percent == -1);

    // Reject impossible levels, wrong headers, wrong report ids and truncated/extended frames.
    ctx = Poll(Collection(), { Battery(101) });
    assert(ctx.out.empty() && writes == 3);
    auto wrongOp = Battery(50);
    wrongOp[1] = 0x64;
    auto wrongId = Battery(50);
    wrongId[0] = 0x54;
    auto shortFrame = Battery(50);
    shortFrame.resize(63);
    auto longFrame = Battery(50);
    longFrame.resize(65);
    ctx = Poll(Collection(), { wrongOp, wrongId, shortFrame, longFrame });
    assert(ctx.out.empty());

    // Only the exact V9 Pro receiver and its 64-byte vendor collection are opened.
    int before = opens;
    ctx = Poll(Collection(0xFF07), { Battery(50) });
    assert(ctx.out.empty() && opens == before);
    ctx = Poll(Collection(0xFF90, 63, 64), { Battery(50) });
    assert(ctx.out.empty() && opens == before);
    ctx = Poll(Collection(0xFF90, 64, 63), { Battery(50) });
    assert(ctx.out.empty() && opens == before);
    auto otherCollection = Collection();
    otherCollection.path = L"\\\\?\\usb#vid_291d&pid_385d&mi_00&col04#other";
    ctx = Poll(otherCollection, { Battery(50) });
    assert(ctx.out.empty() && opens == before);  // never query the non-battery collection

    puts("MCHOSE V9 Pro driver tests passed");
}
