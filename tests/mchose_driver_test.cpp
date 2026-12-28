// Exercise the production MCHOSE mouse driver with simulated feature replies; no hardware access.
#include "../src/drivers/drivers.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>

namespace {
std::map<BYTE, std::vector<std::vector<BYTE>>> pending;
std::wstring product = L"MCHOSE A5 V2 Ultra";
int opens = 0, sets = 0;

HidColl Collection(USHORT vid = 0x3837, USHORT pid = 0x100C, USHORT featLen = 65) {
    HidColl c;
    c.path = L"mchose";
    c.vid = vid;
    c.pid = pid;
    c.caps.UsagePage = 0xFF01;
    c.caps.Usage = 0x0001;
    c.caps.FeatureReportByteLength = featLen;
    return c;
}

std::vector<BYTE> Reply(BYTE report, USHORT vid, int percent, int charging = 0, int flags = 9) {
    std::vector<BYTE> payload(11, 0);
    payload[0] = (BYTE)vid;
    payload[1] = (BYTE)(vid >> 8);
    payload[2] = 0x34;
    payload[3] = 0x40;  // model 0x4034
    payload[8] = (BYTE)flags;
    payload[9] = (BYTE)percent;
    payload[10] = (BYTE)charging;
    std::vector<BYTE> r(65, 0xFF);
    r[0] = report;
    r[1] = 0xF9;
    for (size_t i = 0; i < payload.size(); i++) r[2 + i] = payload[i] ^ 0xFF;
    return r;
}

PollContext Poll(const HidColl& c, std::vector<std::vector<BYTE>> replies) {
    pending.clear();
    pending[0x12] = std::move(replies);
    opens = sets = 0;
    PollContext ctx;
    ctx.colls = { c };
    PollMchose(ctx);
    return ctx;
}
}  // namespace

bool HidDev::OpenFeatureOnly(const HidColl& c) {
    c_ = c;
    h_ = reinterpret_cast<HANDLE>(1);
    ++opens;
    return true;
}
void HidDev::Close() { h_ = INVALID_HANDLE_VALUE; }
bool HidDev::SetFeature(const std::vector<BYTE>& data) {
    ++sets;
    assert(data.size() == c_.featLen());
    assert(data[0] == 0x12 || data[0] == 0x11);
    assert(data[1] == 0xF9);
    assert(std::find_if(data.begin() + 2, data.end(), [](BYTE b) { return b != 0xFF; }) == data.end());
    return true;
}
bool HidDev::GetFeature(BYTE report, std::vector<BYTE>& out) {
    auto it = pending.find(report);
    if (it == pending.end() || it->second.empty()) return false;
    out = it->second.front();
    it->second.erase(it->second.begin());
    return true;
}
std::wstring HidProduct(const HidColl&) { return product; }
std::wstring Hex4(USHORT v) {
    wchar_t text[8];
    swprintf(text, 8, L"%04X", v);
    return text;
}
int Clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

int main() {
    auto ctx = Poll(Collection(), { Reply(0x12, 0x41E4, 73) });
    assert(ctx.out.size() == 1 && ctx.IsClaimed(0x3837, 0x100C));
    assert(ctx.out[0].percent == 73 && ctx.out[0].via == L"2.4 GHz receiver");
    assert(ctx.out[0].key == L"mchose:100C" && opens == 1 && sets == 1);

    // Receivers that only expose the short 0x11 report still work on the same protocol.
    ctx = Poll(Collection(), {});
    pending[0x11] = { Reply(0x11, 0x41E4, 48, 1) };
    opens = sets = 0;
    ctx.colls = { Collection() };
    PollMchose(ctx);
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 48 && ctx.out[0].charging);
    assert(sets == 6);  // five long-report attempts, then one short-report success

    // A5 V2 Ultra's alternate USB identity, with the exact product-name guard.
    ctx = Poll(Collection(0x41E4, 0x1102), { Reply(0x12, 0x41E4, 91) });
    assert(ctx.out.size() == 1 && ctx.IsClaimed(0x41E4, 0x1102));
    assert(ctx.IsClaimed(0x3837, 0x100C));
    assert(ctx.out[0].key == L"mchose:100C" && ctx.out[0].via == L"USB cable");
    product = L"MCHOSE K7 Ultra";
    ctx = Poll(Collection(0x41E4, 0x1102), { Reply(0x12, 0x41E4, 91) });
    assert(ctx.out.empty() && opens == 0);  // shared VID: never probe another product
    product = L"MCHOSE A5 V2 Ultra";

    // An all-zero decoded payload means asleep, not 0%; out-of-range values are rejected.
    std::vector<BYTE> asleep(65, 0xFF);
    asleep[0] = 0x12;
    asleep[1] = 0xF9;
    ctx = Poll(Collection(), { asleep });
    assert(ctx.out.size() == 1 && ctx.out[0].asleep && ctx.out[0].percent == -1);
    ctx = Poll(Collection(), { Reply(0x12, 0x41E4, 101) });
    assert(ctx.out.empty());

    // A non-vendor collection and a report too short for the status payload are ignored.
    auto c = Collection();
    c.caps.UsagePage = 0x0001;
    ctx = Poll(c, { Reply(0x12, 0x41E4, 50) });
    assert(ctx.out.empty() && opens == 0);
    ctx = Poll(Collection(0x3837, 0x100C, 20), { Reply(0x12, 0x41E4, 50) });
    assert(ctx.out.empty() && opens == 0);

    puts("MCHOSE mouse driver tests passed");
}
