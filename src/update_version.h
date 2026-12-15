// Pure string/version logic for the update checker. No Windows or network dependencies,
// so it can be unit-tested on any platform. Tags look like "v1.0.9-hb7".
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

namespace update_version {

// Trim surrounding whitespace and a leading v/V, e.g. " v1.0.9-hb7 " -> "1.0.9-hb7".
inline std::string Normalize(std::string s) {
    const std::size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    const std::size_t e = s.find_last_not_of(" \t\r\n");
    s = s.substr(b, e - b + 1);
    if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) s.erase(0, 1);
    return s;
}

// Split "1.0.9-hb7" into core numbers {1,0,9} and suffix "hb7".
// Non-digit separators are skipped; parsing never throws.
inline std::vector<unsigned long long> CoreNumbers(const std::string& s, std::string* suffix) {
    std::string core = s;
    const std::size_t dash = core.find('-');
    if (dash != std::string::npos) {
        if (suffix) *suffix = core.substr(dash + 1);
        core.erase(dash);
    } else if (suffix) {
        suffix->clear();
    }
    std::vector<unsigned long long> nums;
    std::size_t i = 0;
    while (i < core.size()) {
        while (i < core.size() && (core[i] < '0' || core[i] > '9')) ++i;
        if (i >= core.size()) break;
        unsigned long long v = 0;
        while (i < core.size() && core[i] >= '0' && core[i] <= '9') {
            v = v * 10 + static_cast<unsigned>(core[i] - '0');
            ++i;
        }
        nums.push_back(v);
    }
    return nums;
}

// "hb7" -> 7; no digits -> 0.
inline unsigned long long SuffixNumber(const std::string& s) {
    unsigned long long v = 0;
    bool any = false;
    for (char c : s) {
        if (c >= '0' && c <= '9') {
            v = v * 10 + static_cast<unsigned>(c - '0');
            any = true;
        }
    }
    return any ? v : 0;
}

// True only when remote is strictly newer than local. Empty/invalid inputs never trigger an update.
inline bool IsNewer(const std::string& local, const std::string& remote) {
    const std::string l = Normalize(local);
    const std::string r = Normalize(remote);
    if (l.empty() || r.empty() || l == r) return false;
    std::string ls, rs;
    const std::vector<unsigned long long> ln = CoreNumbers(l, &ls);
    const std::vector<unsigned long long> rn = CoreNumbers(r, &rs);
    if (ln.empty() || rn.empty()) return false;
    const std::size_t n = std::max(ln.size(), rn.size());
    for (std::size_t i = 0; i < n; ++i) {
        const unsigned long long a = i < ln.size() ? ln[i] : 0;
        const unsigned long long b = i < rn.size() ? rn[i] : 0;
        if (a != b) return b > a;
    }
    return SuffixNumber(rs) > SuffixNumber(ls);
}

}  // namespace update_version
