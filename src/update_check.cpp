#include "update_check.h"

#include <windows.h>
#include <winhttp.h>

#include <string>

namespace update_check {
namespace {

const wchar_t* kHost = L"api.github.com";
const wchar_t* kPath = L"/repos/HongBing5/battery-monitor/releases/latest";

// GitHub requires a User-Agent; WinHttpOpen supplies it in the default headers.
// Only the tag_name field is needed, so a targeted substring search avoids a JSON dependency.
std::string ExtractTag(const std::string& body) {
    const std::size_t key = body.find("\"tag_name\"");
    if (key == std::string::npos) return "";
    const std::size_t colon = body.find(':', key + 10);
    if (colon == std::string::npos) return "";
    const std::size_t q1 = body.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    const std::size_t q2 = body.find('"', q1 + 1);
    if (q2 == std::string::npos || q2 <= q1 + 1) return "";
    return body.substr(q1 + 1, q2 - q1 - 1);
}

}  // namespace

std::string LatestTag() {
    HINTERNET session = WinHttpOpen(L"BatteryMonitor", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return "";
    // Short timeouts: an update check must never stall the app on a poor network.
    WinHttpSetTimeouts(session, 5000, 5000, 5000, 5000);

    std::string tag;
    HINTERNET connect = WinHttpConnect(session, kHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = connect ? WinHttpOpenRequest(connect, L"GET", kPath, nullptr,
                                                    WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                    WINHTTP_FLAG_SECURE)
                                : nullptr;
    if (request) {
        const wchar_t* headers = L"Accept: application/vnd.github+json\r\n";
        if (WinHttpSendRequest(request, headers, static_cast<DWORD>(-1L), nullptr, 0, 0, 0) &&
            WinHttpReceiveResponse(request, nullptr)) {
            DWORD status = 0, len = sizeof(status);
            if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                    WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX) &&
                status == 200) {
                std::string body;
                for (DWORD avail = 0; WinHttpQueryDataAvailable(request, &avail) && avail && body.size() < 65536;) {
                    std::string chunk(avail, 0);
                    DWORD got = 0;
                    if (!WinHttpReadData(request, chunk.data(), avail, &got) || !got) break;
                    body.append(chunk.data(), got);
                }
                tag = ExtractTag(body);
            }
        }
    }
    if (request) WinHttpCloseHandle(request);
    if (connect) WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return tag;
}

}  // namespace update_check
