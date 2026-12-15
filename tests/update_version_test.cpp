#include "../src/update_version.h"

#include <cassert>
#include <string>

int main() {
    using update_version::CoreNumbers;
    using update_version::IsNewer;
    using update_version::Normalize;
    using update_version::SuffixNumber;

    assert(Normalize(" v1.0.9-hb7 ") == "1.0.9-hb7");
    assert(Normalize("V2.0.0") == "2.0.0");
    assert(Normalize("   ") == "");

    std::string suffix;
    auto nums = CoreNumbers("1.0.9-hb7", &suffix);
    assert(nums.size() == 3 && nums[0] == 1 && nums[1] == 0 && nums[2] == 9);
    assert(suffix == "hb7");
    assert(SuffixNumber("hb7") == 7);
    assert(SuffixNumber("") == 0);

    // Same version, with and without the leading v.
    assert(!IsNewer("1.0.9-hb7", "v1.0.9-hb7"));
    assert(!IsNewer("v1.0.9-hb7", "1.0.9-hb7"));
    assert(!IsNewer("1.0.9-hb7", "1.0.9-hb7"));

    // Newer hb suffix.
    assert(IsNewer("1.0.9-hb6", "1.0.9-hb7"));
    assert(IsNewer("1.0.9-hb7", "v1.0.9-hb8"));
    assert(!IsNewer("1.0.9-hb8", "1.0.9-hb7"));

    // Newer core version wins even when hb resets.
    assert(IsNewer("1.0.9-hb9", "2.0.0-hb1"));
    assert(!IsNewer("2.0.0-hb1", "1.0.9-hb9"));
    assert(IsNewer("1.0.8-hb9", "1.0.9-hb1"));

    // Local dev build (0.0.0) should see the published release as newer.
    assert(IsNewer("0.0.0", "v1.0.9-hb7"));

    // Empty or malformed remote must never produce a false update.
    assert(!IsNewer("1.0.9-hb7", ""));
    assert(!IsNewer("1.0.9-hb7", "   "));
    assert(!IsNewer("", "v1.0.9-hb7"));
    assert(!IsNewer("1.0.9-hb7", "not-a-version"));

    return 0;
}
