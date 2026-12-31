#pragma once
#include <string>
#include <algorithm>
#include <cstdint>
#include "Native/Core/Reasons.h"
using Str = std::wstring;
struct Recovery {
    Str network;
    unsigned attempts = 0, waits = 0;
    bool active = false;
    enum Result { Wait, Connect, Expired };
    Result tick(const Str &route) {
        if (!active || network.empty() || attempts >= 3 || waits >= 60)
            return Expired;
        if (network != route) {
            ++waits;
            return Wait;
        }
        ++attempts;
        return Connect;
    }
    bool retry(int reason) const {
        return active && attempts < 3 &&
               (reason == OFF_CHALLENGE_FAILED || reason == OFF_SERVER_BUSY || reason == OFF_TIMEOUT);
    }
    unsigned delay() const { return attempts == 0 ? 2 : attempts == 1 ? 5 : 12; }
    void begin(const Str &key) {
        network = key;
        attempts = waits = 0;
        active = !key.empty();
    }
    void clear() { *this = Recovery{}; }
};
inline Str networkKey(const Str &mac, uint32_t ip, unsigned prefix, uint32_t gateway) {
    if (mac.empty() || !ip || !prefix || prefix > 32)
        return {};
    return mac + L"/" + std::to_wstring(ip & (UINT32_MAX << (32 - prefix))) + L"/" + std::to_wstring(prefix) +
           L"/" + std::to_wstring(gateway);
}
inline bool validInput(const Str &val, size_t limit) {
    return !val.empty() && val.size() <= limit &&
           std::all_of(val.begin(), val.end(), [](wchar_t c) { return c >= 32 && c <= 126; });
}
inline bool shouldKeep(bool on, bool keep, bool pluggedOnly, bool onAC) {
    return on && keep && (!pluggedOnly || onAC);
}
