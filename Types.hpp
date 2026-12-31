#pragma once
#include "Policy.hpp"
enum Pref { Remember, Auto, Wake, Keep, AC, Launch, Quiet, NoWeb, PrefCount };
struct Adapter {
    Str name, mac, key;
    unsigned long local = 0;
    bool wireless = false;
};
enum class Page { Home, Settings, Nic, Guide, About };
enum class Phase { Idle, Starting, Online, Waiting, Stopping };
static const wchar_t *caption(Phase s) {
    switch (s) {
    case Phase::Online:
        return L"已连接";
    case Phase::Starting:
        return L"正在连接";
    case Phase::Waiting:
        return L"等待网络";
    case Phase::Stopping:
        return L"正在断开";
    default:
        return L"未连接";
    }
}
enum Action {
    None,
    Config,
    Close,
    Back,
    EyeBtn,
    Network,
    ActionButton,
    CopyIP,
    Help,
    About,
    Quit,
    Refresh,
    AutoCard,
    Next,
    Prev,
    CopyMAC,
    Website,
    Support,
    Opt = 50,
    Device = 100
};
struct Hit {
    int id, x, y, w, h;
    bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};
using C = unsigned;
struct Palette {
    C fg, weak, blue, accent, bg, card, line, outline, contrast, foot;
};
constexpr Palette day{0x192531, 0x536373, 0x006abe, 0x006ec4, 0xf1f6fb,
                      0xfdfeff, 0xdce3ea, 0x687886, 0xffffff, 0xeaf1f7};
constexpr Palette night{0xf1f4fb, 0xb7c4d3, 0x83cdfd, 0x78caff, 0x1f2935,
                        0x2c3641, 0x414b55, 0xbac5cf, 0x0b2338, 0x222f3b};
