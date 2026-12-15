// Protocol tests for the HECATE G3M PRO receiver (320F:706E / 706B), no hardware required.
#include "../src/drivers/hecate_g3m_protocol.h"

#include <cassert>
#include <cstdio>

namespace {

std::vector<std::uint8_t> Reply(int percent, int flags, bool echoChecksum = true) {
    std::vector<std::uint8_t> r(hecate_g3m::kReportLen, 0);
    r[0] = 0x04;
    r[3] = 0x1A;
    r[4] = 0x06;
    r[8] = (std::uint8_t)percent;
    r[9] = (std::uint8_t)flags;
    if (echoChecksum) {
        r[1] = 0x20;  // the dongle echoes the request checksum
    } else {
        unsigned sum = 0;
        for (std::size_t i = 3; i < hecate_g3m::kReportLen; i++) sum += r[i];
        r[1] = (std::uint8_t)(sum & 0xFF);
        r[2] = (std::uint8_t)((sum >> 8) & 0xFF);
    }
    return r;
}

}  // namespace

int main() {
    using namespace hecate_g3m;
    Reading b;

    // Request frame matches the verified implementation: 64 bytes, [04][20][00][1A][06].
    auto req = Request();
    assert(req.size() == 64 && req[0] == 0x04 && req[1] == 0x20 && req[3] == 0x1A && req[4] == 0x06);

    // On battery, 78% (the value used in the upstream hardware test).
    assert(Decode(Reply(78, 0), b));
    assert(b.percent == 78 && !b.charging);

    // Charging over the receiver: flags 2.
    assert(Decode(Reply(45, 2), b));
    assert(b.percent == 45 && b.charging);

    // Charging over USB: flags 1, full.
    assert(Decode(Reply(100, 1), b));
    assert(b.percent == 100 && b.charging);

    // Running checksum instead of the echoed 0x20 is also accepted.
    assert(Decode(Reply(57, 0, false), b));
    assert(b.percent == 57 && !b.charging);

    // Bad frames are rejected.
    auto bad = Reply(60, 0);
    bad[3] = 0x00;
    assert(!Decode(bad, b));
    bad = Reply(60, 0);
    bad[8] = 101;
    assert(!Decode(bad, b));
    bad = Reply(60, 0);
    unsigned realSum = 0;
    for (std::size_t i = 3; i < hecate_g3m::kReportLen; i++) realSum += bad[i];
    bad[1] = (std::uint8_t)((realSum + 1) & 0xFF);  // checksum neither 0x20 nor the running sum
    bad[2] = (std::uint8_t)(((realSum + 1) >> 8) & 0xFF);
    assert(!Decode(bad, b));
    bad = Reply(60, 0);
    bad.resize(32);
    assert(!Decode(bad, b));

    std::puts("HECATE G3M PRO protocol tests passed");
}
