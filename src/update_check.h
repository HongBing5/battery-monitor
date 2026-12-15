// Reads the newest published release tag from GitHub. No UI, no exceptions.
#pragma once

#include <string>

namespace update_check {

// Returns e.g. "v1.0.9-hb8", or an empty string on any failure
// (offline, proxy problem, HTTP error, malformed body). Safe to call off the UI thread.
std::string LatestTag();

}  // namespace update_check
