// Render the production view templates into a bounds checker without Win32.
#include <vector>
#include <cassert>
#include <cstdio>
#include "Types.hpp"
#include "assets/icons.h"
struct Check {
    Palette p = day;
    std::vector<Hit> actions;
    void bounds(int x, int y, int w, int h) {
        assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 348 && y + h <= 452);
    }
    void mark(int id, int x, int y, int w, int h) {
        bounds(x, y, w, h);
        for (const auto &r : actions)
            assert(x + w <= r.x || r.x + r.w <= x || y + h <= r.y || r.y + r.h <= y);
        actions.push_back({id, x, y, w, h});
    }
    void box(int x, int y, int w, int h, int, C, C = 0, int = 255) { bounds(x, y, w, h); }
    void symbol(int, int x, int y, int size = 17, int = 0) { bounds(x, y, size, size); }
    void text(const Str &, int x, int y, int w, int h, float, C, bool = false, int = 0, bool = false) {
        bounds(x, y, w, h);
    }
    void line(int x, int y, int w, C) { bounds(x, y, w, 1); }
    void card(int y, int h) { bounds(16, y, 316, h); }
    void logo(int x, int y, int sz) { bounds(x, y, sz, sz); }
    void actionIcon(int id, int xicon, int x, int y, int = 0) { mark(id, x, y, 30, 30); }
    void heading(const Str &, bool back) {
        mark(back ? Back : Config, back ? 13 : 261, 10, 30, 30);
        mark(Close, 308, 10, 30, 30);
        mark(Quit, 268, 411, 68, 32);
    }
    void hero(const Str &, const Str &, bool) { bounds(16, 51, 316, 116); }
    void toggle(int x, int y, bool) { bounds(x, y, 35, 18); }
    void check(int id, int x, int y, const Str &, bool, bool enabled) {
        if (enabled)
            mark(Opt + id, x - 3, y, 91, 26);
    }
    void link(int id, int, const Str &s) { mark(id, 12, 411, 34 + int(s.size()) * 14, 32); }
    void option(int id, int y, int, const Str &, bool, bool disabled = false) {
        if (!disabled)
            mark(Opt + id, 17, y, 314, 38);
    }
    void button(int y, const Str &, bool, bool enabled) {
        if (enabled)
            mark(ActionButton, 16, y, 316, 36);
    }
    bool has(int id) {
        return std::any_of(actions.begin(), actions.end(), [=](Hit h) { return h.id == id; });
    }
};
struct Model {
    int user = 1, pass = 2, offset = 0;
    unsigned long long since = 0;
    int GetFocus() { return 0; }
    unsigned long long GetTickCount64() { return 3661000; }
    Phase phase = Phase::Idle;
    Page page = Page::Home;
    bool idle() { return phase == Phase::Idle; }
    bool online() { return phase == Phase::Online; }
    Str signedUser = L"sample", ip = L"192.0.2.1";
    Adapter active, current;
    std::vector<Adapter> cards;
    bool plugged = false, revealed = false;
    struct {
        bool v[PrefCount]{};
        Str manual;
    } opts;
#include "Views.inc"
};
int main() {
    Model m;
    for (auto phase : {Phase::Idle, Phase::Starting, Phase::Waiting, Phase::Stopping, Phase::Online}) {
        m.phase = phase;
        for (bool on : {false, true}) {
            m.opts.v[Keep] = m.opts.v[Remember] = on;
            Check home;
            m.drawHome(home);
            assert(home.has(Quit) && home.has(Config) &&
                   home.has(ActionButton) == (phase != Phase::Stopping));
            assert(home.has(CopyIP) == m.online() && home.has(Opt + Auto) == (m.idle() && on));
            Check prefs;
            m.drawSettings(prefs);
            assert(prefs.has(Opt + AC) == on && prefs.has(Opt + Wake) && prefs.has(About) &&
                   prefs.has(Network));
            for (int n = 0; n < 11; n++) {
                m.cards.resize(n);
                for (m.offset = 0; m.offset < std::max(1, n); m.offset += 3) {
                    Check nic;
                    m.drawNic(nic);
                    assert(nic.has(AutoCard) && nic.has(Refresh) && nic.has(Next) == (m.offset + 3 < n));
                }
            }
            for (auto view : {Page::About, Page::Guide}) {
                m.page = view;
                Check info;
                m.drawInfo(info);
                assert(info.has(Back) && info.has(Quit));
            }
        }
    }
    puts("PASS: page geometry, hit regions, state-specific controls and adapter paging");
}
