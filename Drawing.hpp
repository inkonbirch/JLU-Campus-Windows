#pragma once
#include "Platform.hpp"
namespace gp = Gdiplus;
struct Picture {
    IStream *stream = nullptr;
    std::unique_ptr<gp::Bitmap> data;
    void load(int id) {
        auto info = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
        if (!info)
            return;
        auto buf = LockResource(LoadResource(nullptr, info));
        if (!buf)
            return;
        stream = SHCreateMemStream((const BYTE *)buf, SizeofResource(nullptr, info));
        if (stream)
            data.reset(gp::Bitmap::FromStream(stream));
    }
    ~Picture() {
        data.reset();
        if (stream)
            stream->Release();
    }
};
struct Assets {
    Picture banner, logo, icons;
    Assets() {
        banner.load(101);
        logo.load(102);
        icons.load(103);
    }
};
#include "Types.hpp"
inline gp::Color rgb(C c, int alpha = 255) {
    return gp::Color((unsigned(alpha) << 24) | c);
}
inline COLORREF colorRef(C c) {
    return RGB(c >> 16, (c >> 8) & 255, c & 255);
}
struct Draw {
    gp::Graphics g;
    Assets &a;
    bool dark;
    Palette p;
    std::vector<Hit> &hits;
    int hover, focus;
    Draw(HDC dc, float scale, Assets &a, bool dark, std::vector<Hit> &btns, int hot, int key)
        : g(dc), a(a), dark(dark), p(dark ? night : day), hits(btns), hover(hot), focus(key) {
        hits.clear();
        g.SetPageUnit(gp::UnitPixel);
        g.ScaleTransform(scale, scale);
        g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        g.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
        g.SetTextRenderingHint(gp::TextRenderingHintClearTypeGridFit);
        g.Clear(rgb(p.bg));
    }
    static void path(gp::GraphicsPath &v, float x, float y, float w, float h, float r) {
        if (!r) {
            v.AddRectangle(gp::RectF(x, y, w, h));
            return;
        }
        float d = r * 2;
        v.AddArc(x, y, d, d, 180, 90);
        v.AddArc(x + w - d, y, d, d, 270, 90);
        v.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        v.AddArc(x, y + h - d, d, d, 90, 90);
        v.CloseFigure();
    }
    void box(float x, float y, float w, float h, float r, C bg, C edge = 0, int alpha = 255) {
        gp::GraphicsPath z;
        path(z, x, y, w, h, r);
        gp::SolidBrush b(rgb(bg, alpha));
        g.FillPath(&b, &z);
        if (edge) {
            gp::Pen pen(rgb(edge), 1.f);
            g.DrawPath(&pen, &z);
        }
    }
    void line(int x, int y, int w, C c) {
        gp::Pen pen(rgb(c));
        g.DrawLine(&pen, x, y, x + w, y);
    }
    void dot(float x, float y, float r, C c) {
        gp::SolidBrush b(rgb(c));
        g.FillEllipse(&b, x - r, y - r, r * 2, r * 2);
    }
    void text(const Str &s, float x, float y, float w, float h, float sz, C c, bool bold = false,
              int align = 0, bool wrap = false) {
        bool ascii = std::all_of(s.begin(), s.end(), [](wchar_t ch) { return ch < 128; });
        gp::FontFamily fam(ascii ? L"Segoe UI" : L"Microsoft YaHei UI");
        auto family = fam.IsAvailable() ? &fam : gp::FontFamily::GenericSansSerif();
        gp::Font f(family, sz,
                   bold && family->IsStyleAvailable(gp::FontStyleBold) ? gp::FontStyleBold
                                                                       : gp::FontStyleRegular,
                   gp::UnitPixel);
        gp::StringFormat fmt(gp::StringFormat::GenericTypographic());
        fmt.SetFormatFlags(wrap ? 0 : gp::StringFormatFlagsNoWrap);
        fmt.SetTrimming(gp::StringTrimmingEllipsisCharacter);
        fmt.SetLineAlignment(gp::StringAlignmentCenter);
        fmt.SetAlignment(align == 0   ? gp::StringAlignmentNear
                         : align == 1 ? gp::StringAlignmentCenter
                                      : gp::StringAlignmentFar);
        gp::SolidBrush b(rgb(c));
        g.DrawString(s.c_str(), -1, &f, gp::RectF(x, y, w, h), &fmt, &b);
    }
    void symbol(int n, int x, int y, int size = 17, int palette = 0) {
        if (!a.icons.data)
            return;
        g.DrawImage(a.icons.data.get(), gp::Rect(x, y, size, size), n * 64, ((dark ? 4 : 0) + palette) * 64,
                    64, 64, gp::UnitPixel);
    }
    void mark(int id, int x, int y, int w, int h) {
        hits.push_back({id, x, y, w, h});
        if (hover == id || focus == id)
            box(x + 1, y + 1, w - 2, h - 2, 4, id == Close ? 0xd84049 : p.blue, focus == id ? p.blue : 0,
                id == Close ? 120 : 24);
    }
    void actionIcon(int id, int symbolID, int x, int y, int col = 0) {
        mark(id, x, y, 30, 30);
        symbol(symbolID, x + 6, y + 6, 18, col);
    }
    void logo(int x, int y, int size) {
        if (a.logo.data)
            g.DrawImage(a.logo.data.get(), x, y, size, size);
    }
    void heading(const Str &title, bool back) {
        if (back)
            actionIcon(Back, glyph::ArrowLeft, 13, 10);
        else
            logo(14, 11, 28);
        text(title, 49, 0, 198, 51, 15, p.fg, true);
        if (!back) {
            actionIcon(Config, glyph::Settings, 261, 10);
            box(298, 17, 1, 16, 0, p.line);
        }
        actionIcon(Close, glyph::X, 308, 10);
        box(0, 403, 348, 49, 0, p.foot);
        line(0, 403, 348, p.line);
        mark(Quit, 268, 411, 68, 32);
        symbol(glyph::Power, 280, 419, 16, 1);
        text(L"退出", 302, 411, 36, 32, 13, p.weak);
    }
    void hero(const Str &state, const Str &caption, bool on) {
        gp::GraphicsPath z;
        path(z, 16, 51, 316, 116, 8);
        auto saved = g.Save();
        g.SetClip(&z);
        box(16, 51, 316, 116, 0, 0x006ccd);
        if (a.banner.data)
            g.DrawImage(a.banner.data.get(), 16, 51, 316, 116);
        if (!on || dark)
            box(16, 51, 316, 116, 0, 0x153550, 0, dark ? 50 : 35);
        gp::LinearGradientBrush fade(gp::Point(16, 51), gp::Point(229, 51), rgb(0x053789, 64),
                                     rgb(0x053789, 0));
        fade.SetWrapMode(gp::WrapModeTileFlipX);
        g.FillRectangle(&fade, 16, 51, 213, 116);
        g.Restore(saved);
        dot(37, 77, 4, on ? 0x67ffce : 0xdae9fb);
        text(L"J L U   C A M P U S", 47, 67, 170, 19, 10, 0xffffff, true);
        text(state, 33, 87, 166, 38, 25, 0xffffff, true);
        text(caption, 33, 128, 166, 22, on ? 14 : 12, 0xffffff);
    }
    void toggle(int x, int y, bool on, bool disabled = false) {
        box(x, y, 35, 18, 9, on ? p.accent : p.card, on ? p.accent : p.outline);
        dot(x + (on ? 26 : 9), y + 9, 5, on ? p.contrast : p.weak);
        if (disabled)
            box(x - 1, y - 1, 37, 20, 10, p.card, 0, 125);
    }
    void option(int id, int y, int icon, const Str &name, bool on, bool disabled = false) {
        symbol(icon, 29, y + 10, 17, 2);
        text(name, 55, y, 218, 38, 13.5, p.fg);
        toggle(284, y + 10, on);
        if (!disabled)
            mark(Opt + id, 17, y, 314, 38);
        else
            box(18, y, 312, 37, 4, p.card, 0, 138);
    }
    void check(int id, int x, int y, const Str &s, bool on, bool enabled = true) {
        box(x, y + 5, 16, 16, 3, on ? p.accent : p.card, on ? p.accent : p.outline);
        if (on)
            symbol(glyph::Check, x + 1, y + 6, 14, 3);
        text(s, x + 24, y, 76, 26, 13, p.fg);
        if (enabled)
            mark(Opt + id, x - 3, y, 91, 26);
        else
            box(x - 2, y, 90, 26, 0, p.bg, 0, 120);
    }
    void link(int id, int icon, const Str &s) {
        symbol(icon, 17, 420, 16, 2);
        text(s, 40, 411, 165, 32, 13, p.blue);
        mark(id, 12, 411, 34 + int(s.size()) * 14, 32);
    }
    void card(int y, int h) { box(16, y, 316, h, 7, p.card, p.line); }
    void button(int y, const Str &s, bool accent, bool enabled = true) {
        box(16, y, 316, 36, 5, accent ? p.accent : p.card, accent ? p.accent : p.line);
        text(s, 18, y, 312, 36, 14, accent ? p.contrast : p.fg, false, 1);
        if (enabled)
            mark(ActionButton, 16, y, 316, 36);
    }
};
