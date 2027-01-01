template <class Canvas> void drawHome(Canvas &d) {
    auto p = d.p;
    d.heading(L"吉大校园网", false);
    Str hint;
    if (online()) {
        auto seconds = (GetTickCount64() - since) / 1000;
        wchar_t t[40] = {};
        swprintf(t, 40, L"%02llu:%02llu:%02llu", seconds / 3600, seconds / 60 % 60, seconds % 60);
        hint = t;
    } else if (idle())
        hint = current.local ? L"请输入校园网账号" : L"请先接入校园网";
    else if (phase == Phase::Waiting)
        hint = L"正在等待原网络恢复";
    else if (phase == Phase::Starting)
        hint = L"正在验证账号";
    else
        hint = L"正在结束本次连接";
    d.hero(caption(phase), hint, online());
    if (online()) {
        d.card(180, 145);
        for (int i = 0; i < 3; i++) {
            int y = 180 + i * 48;
            if (i)
                d.line(17, y, 314, p.line);
            d.symbol(i == 0   ? glyph::UserRound
                     : i == 1 ? glyph::Globe
                              : glyph::EthernetPort,
                     29, y + 15, 17, 2);
            d.text(i == 0 ? L"账号" : i == 1 ? L"校园网 IP" : L"网卡", 55, y, 80, 48, 13.5, p.weak);
            d.text(i == 0   ? signedUser
                   : i == 1 ? ip
                            : active.name,
                   137, y, i == 1 ? 154 : 182, 48, 14, p.fg, false, 2);
        }
        d.actionIcon(CopyIP, glyph::Copy, 295, 237, 1);
        d.text(L"保持在线", 17, 410, 60, 33, 13, p.fg);
        d.toggle(79, 418, opts.v[Keep]);
        d.mark(Opt + Keep, 12, 411, 112, 33);
        if (opts.v[Keep] && opts.v[AC] && !plugged)
            d.text(L"等待接电", 123, 411, 105, 33, 12, p.weak);
    } else {
        for (int i = 0; i < 3; i++) {
            int y = 180 + i * 41;
            d.box(16, y, 316, 35, 5, p.card, p.line);
            d.line(20, y + 35, 308,
                   (i == 0 && GetFocus() == user) || (i == 1 && GetFocus() == pass) ? p.accent : p.outline);
            d.symbol(i == 0   ? glyph::UserRound
                     : i == 1 ? glyph::LockKeyhole
                              : glyph::EthernetPort,
                     29, y + 9, 16, 1);
        }
        if (idle())
            d.actionIcon(EyeBtn, revealed ? glyph::EyeOff : glyph::Eye, 295, 223, 1);
        else {
            d.text(signedUser, 55, 180, 245, 35, 14, p.fg);
            d.text(L"••••••••", 55, 221, 229, 35, 15, p.fg);
        }
        d.text(L"网卡", 55, 262, 65, 35, 13, p.fg);
        Str name = current.local ? current.name : opts.manual.empty() ? L"未连接" : L"网卡不可用";
        d.text((opts.manual.empty() ? Str(L"自动选择 · ") : L"") + name, 102, 262, 194, 35, 13, p.weak, false,
               2);
        d.symbol(glyph::ChevronDown, 305, 272, 15, 1);
        d.mark(Network, 16, 262, 316, 35);
        d.check(Remember, 17, 304, L"记住密码", opts.v[Remember], idle());
        d.check(Auto, 238, 304, L"自动登录", opts.v[Auto], idle() && opts.v[Remember]);
        d.link(Help, glyph::CircleHelp, L"首次使用帮助");
    }
    d.button(352,
             idle()                     ? L"连接校园网"
             : online()                 ? L"断开连接"
             : phase == Phase::Stopping ? L"正在断开"
                                        : L"取消连接",
             idle(), phase != Phase::Stopping);
}
template <class Canvas> void drawSettings(Canvas &d) {
    auto p = d.p;
    d.heading(L"设置", true);
    d.card(51, 116);
    d.line(17, 90, 314, p.line);
    d.line(17, 128, 314, p.line);
    d.option(Wake, 52, glyph::Sunrise, L"唤醒后自动重连", opts.v[Wake]);
    d.option(Keep, 90, glyph::MoonStar, L"保持在线", opts.v[Keep]);
    d.option(AC, 128, glyph::Plug, L"仅接通电源时保持在线", opts.v[AC], !opts.v[Keep]);
    d.text(L"保持在线可防止电脑空闲时睡眠，仍可锁屏。唤醒后", 19, 172, 311, 21, 12, p.weak);
    d.text(L"仅在睡前已连接且网段匹配时自动重连。", 19, 191, 311, 21, 12, p.weak);
    d.card(224, 116);
    d.line(17, 263, 314, p.line);
    d.line(17, 301, 314, p.line);
    d.option(Launch, 225, glyph::Power, L"登录 Windows 时启动", opts.v[Launch]);
    d.option(Quiet, 263, glyph::PanelBottom, L"启动时收起到系统托盘", opts.v[Quiet]);
    d.option(NoWeb, 301, glyph::AppWindow, L"登录后不打开校园网之窗", opts.v[NoWeb]);
    d.card(350, 39);
    d.symbol(glyph::EthernetPort, 29, 361, 17, 2);
    d.text(L"网卡", 55, 350, 70, 39, 13.5, p.fg);
    d.text(online()               ? active.name
           : opts.manual.empty()  ? L"自动选择"
           : current.name.empty() ? L"网卡不可用"
                                  : current.name,
           125, 350, 169, 39, 13, p.weak, false, 2);
    d.symbol(glyph::ChevronRight, 305, 362, 15, 1);
    d.mark(Network, 16, 350, 316, 39);
    d.link(About, glyph::Info, L"关于");
}
template <class Canvas> void drawNic(Canvas &d) {
    auto p = d.p;
    d.heading(L"网卡", true);
    d.card(51, 44);
    d.symbol(glyph::Monitor, 29, 64, 17, 2);
    d.text(L"自动选择", 55, 51, 200, 44, 14, p.fg);
    if (opts.manual.empty())
        d.symbol(glyph::Check, 301, 64, 17, 2);
    d.mark(AutoCard, 16, 51, 316, 44);
    for (int i = offset; i < (int)cards.size() && i < offset + 3; i++) {
        const auto &c = cards[i];
        int y = 105 + 58 * (i - offset);
        d.card(y, 52);
        d.symbol(c.wireless ? glyph::Wifi : glyph::EthernetPort, 29, y + 17, 17, 2);
        d.text(c.name, 55, y + 2, 236, 25, 14, p.fg);
        d.text(c.mac, 55, y + 25, 236, 21, 12, p.weak);
        if (c.mac == opts.manual)
            d.symbol(glyph::Check, 301, y + 17, 17, 2);
        d.mark(Device + i, 16, y, 316, 52);
    }
    if (cards.empty())
        d.text(L"未找到可用的网卡，请接入校园网后刷新。", 20, 111, 309, 52, 13, p.weak, false, 0, true);
    if (offset > 0) {
        d.text(L"上一页", 19, 278, 70, 29, 13, p.blue);
        d.mark(Prev, 16, 278, 72, 29);
    }
    if (offset + 3 < (int)cards.size()) {
        d.text(L"下一页", 255, 278, 73, 29, 13, p.blue, false, 2);
        d.mark(Next, 254, 278, 76, 29);
    }
    auto chosen = online() ? active : current;
    if (!chosen.mac.empty()) {
        d.text(L"当前地址", 19, 314, 65, 30, 13, p.weak);
        d.text(chosen.mac, 85, 314, 207, 30, 14, p.fg, false, 2);
        d.actionIcon(CopyMAC, glyph::Copy, 297, 314, 1);
    }
    d.text(idle() ? L"只选择本机网卡，不修改学校的绑定记录。" : L"请先断开连接再更换网卡。", 19, 347, 309, 45,
           13, p.weak, false, 0, true);
    d.link(Refresh, glyph::RefreshCw, L"重新检测");
}
template <class Canvas> void drawInfo(Canvas &d) {
    auto p = d.p;
    if (page == Page::About) {
        d.heading(L"关于", true);
        d.logo(132, 65, 84);
        d.text(L"吉大校园网", 20, 156, 308, 34, 21, p.fg, true, 1);
        d.text(L"JLU Campus for Windows  ·  2.0.1", 16, 193, 316, 24, 13, p.weak, false, 1);
        d.text(L"吉林大学校园网非官方客户端", 16, 218, 316, 22, 13, p.weak, false, 1);
        d.box(16, 259, 316, 85, 8, p.blue, 0, 22);
        d.text(L"特别鸣谢", 16, 270, 316, 25, 13, p.blue, false, 1);
        d.text(L"Zx文   ·   小闹钟", 16, 293, 316, 34, 17, p.fg, true, 1);
        d.text(L"基于 code4lala / drcom-jlu-qt", 16, 356, 316, 26, 12, p.weak, false, 1);
    } else {
        d.heading(L"首次使用帮助", true);
        auto step = [&](int y, const Str &t, const Str &body) {
            d.text(t, 20, y, 308, 25, 14, p.blue, true);
            d.text(body, 20, y + 24, 308, 46, 13, p.fg, false, 0, true);
        };
        step(48, L"首次接入", L"请先在校园网自助平台开户。已有校园网账号可直接登录。");
        step(123, L"无线网络", L"先连接 JLU.PC，再输入吉大邮箱用户名（不含 @ 和后缀）与密码。");
        step(198, L"宿舍有线网络", L"请核对学校登记的 MAC 地址与 IP 配置。更换网卡后请重新核对绑定记录。");
        d.card(286, 92);
        d.line(17, 332, 314, p.line);
        for (int i = 0; i < 2; i++) {
            int y = 286 + 46 * i;
            d.text(i ? L"校园网常见问题" : L"校园网自助平台", 29, y, 246, 46, 14, p.blue);
            d.symbol(glyph::ExternalLink, 300, y + 14, 17, 1);
            d.mark(i ? Support : Website, 16, y, 316, 46);
        }
    }
    d.link(Back, glyph::ArrowLeft, L"返回");
}
