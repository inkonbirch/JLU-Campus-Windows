#include "Drawing.hpp"
#include <atomic>
extern thread_local unsigned long loginAddress;
struct Window {
    HWND h = nullptr, user = nullptr, pass = nullptr;
    HBRUSH inputBrush = nullptr;
    HFONT font = nullptr;
    HINSTANCE module = GetModuleHandleW(nullptr);
    UINT restart = RegisterWindowMessageW(L"TaskbarCreated");
    Assets assets;
    NOTIFYICONDATAW tray{};
    bool installed = false, dark = false, revealed = false, plugged = true, blocking = false;
    bool sleeping = false, resumeSession = false, closing = false, startup = false, retryOnWake = false;
    Page page = Page::Home, previous = Page::Home;
    Phase phase = Phase::Idle;
    Options opts;
    Recovery recovery;
    std::vector<Adapter> cards;
    Adapter current, active;
    std::vector<Hit> hits;
    int over = 0, key = 0, press = 0, offset = 0;
    float scale = 1;
    ULONGLONG since = 0, next = 0, noticeEnd = 0, lastUpdate = 0;
    Str signedUser, ip, notice;
    CampusSession *session = nullptr;
    std::thread worker;
    // Window messages are only wakeups. The worker owns the result values.
    std::atomic<unsigned long> pendingAddress{0};
    std::atomic<int> pendingResult{-1};
    bool automatic = false;
    bool idle() const { return phase == Phase::Idle; }
    bool online() const { return phase == Phase::Online; }
    bool editing() const { return idle() && page == Page::Home; }
    int px(float v) const { return (int)std::lround(scale * v); }
    void redraw() { InvalidateRect(h, nullptr, FALSE); }
    void syncNetwork() {
        cards = adapters();
        current = selectAdapter(cards, opts.manual);
        if (offset >= (int)cards.size())
            offset = 0;
        lastUpdate = GetTickCount64();
    }
    void theme() {
        dark = !flag(ThemeKey, L"AppsUseLightTheme", true);
        if (inputBrush)
            DeleteObject(inputBrush);
        inputBrush = CreateSolidBrush(colorRef((dark ? night : day).card));
        BOOL use = dark;
        DwmSetWindowAttribute(h, 20, &use, sizeof(use));
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
    }
    void updateTray() {
        if (!h || closing)
            return;
        tray.cbSize = sizeof(tray);
        tray.hWnd = h;
        tray.uID = 1;
        tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        tray.uCallbackMessage = WM_TRAY;
        int n = (flag(ThemeKey, L"SystemUsesLightTheme", false) ? 10 : 13) + (idle() ? 0 : online() ? 2 : 1);
        int side = GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForWindow(h));
        auto old = tray.hIcon;
        tray.hIcon = (HICON)LoadImageW(module, MAKEINTRESOURCEW(n), IMAGE_ICON, side, side, 0);
        swprintf(tray.szTip, 128, L"吉大校园网 · %ls", caption(phase));
        if (!installed || !Shell_NotifyIconW(NIM_MODIFY, &tray))
            installed = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
        if (old)
            DestroyIcon(old);
    }
    void show(bool anchor = true) {
        if (anchor) {
            POINT pt;
            GetCursorPos(&pt);
            MONITORINFO mi{sizeof(mi)};
            GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
            auto &w = mi.rcWork;
            SetWindowPos(h, HWND_TOP, std::max<LONG>(w.left, w.right - px(360)),
                         std::max<LONG>(w.top, w.bottom - px(464)), 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        }
        if (idle())
            syncNetwork();
        ShowWindow(h, SW_SHOWNORMAL);
        SetForegroundWindow(h);
        redraw();
        if (editing())
            SetFocus(GetWindowTextLengthW(user) ? pass : user);
    }
    void say(const Str &s, bool error = false) {
        if (error) {
            if (!IsWindowVisible(h))
                show();
            MessageBoxW(h, s.c_str(), Title, MB_OK | MB_ICONINFORMATION);
        } else {
            notice = s;
            noticeEnd = GetTickCount64() + 2000;
            redraw();
        }
    }
    void power() {
        SYSTEM_POWER_STATUS status{};
        plugged = GetSystemPowerStatus(&status) && status.ACLineStatus == 1;
        bool target = shouldKeep(online(), opts.v[Keep], opts.v[AC], plugged);
        if (target != blocking) {
            if (SetThreadExecutionState(ES_CONTINUOUS | (target ? ES_SYSTEM_REQUIRED : 0)))
                blocking = target;
            else if (target)
                say(L"无法阻止空闲睡眠");
        }
    }
    void secret(bool visible) {
        revealed = visible;
        SendMessageW(pass, EM_SETPASSWORDCHAR, visible ? 0 : 0x25cf, 0);
        InvalidateRect(pass, nullptr, TRUE);
    }
    void edits() {
        bool enable = editing();
        if (!enable && (GetFocus() == user || GetFocus() == pass))
            SetFocus(h);
        ShowWindow(user, enable ? SW_SHOWNA : SW_HIDE);
        ShowWindow(pass, enable ? SW_SHOWNA : SW_HIDE);
        if (!enable)
            secret(false);
    }
    void layout() {
        auto old = font;
        font = CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0,
                           CLEARTYPE_QUALITY, 0, L"Segoe UI");
        for (HWND field : {user, pass}) {
            SendMessageW(field, WM_SETFONT, (WPARAM)font, TRUE);
            SendMessageW(field, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
            MoveWindow(field, px(55), px(field == user ? 188 : 229), px(field == user ? 262 : 232), px(21),
                       TRUE);
        }
        if (old)
            DeleteObject(old);
        DWORD rounded = 2;
        if (FAILED(DwmSetWindowAttribute(h, 33, &rounded, sizeof(rounded)))) {
            HRGN region = CreateRoundRectRgn(0, 0, px(348) + 1, px(452) + 1, px(18), px(18));
            if (!SetWindowRgn(h, region, TRUE))
                DeleteObject(region);
        }
    }
    void navigate(Page dest) {
        if (dest == Page::Nic || dest == Page::Guide || dest == Page::About)
            previous = page;
        if (dest == Page::Nic) {
            syncNetwork();
            offset = 0;
        }
        page = dest;
        key = over = press = 0;
        hits.clear();
        notice.clear();
        edits();
        redraw();
    }
    void hide() {
        navigate(Page::Home);
        secret(false);
        if (installed)
            ShowWindow(h, SW_HIDE);
        else
            say(L"暂时无法建立系统托盘图标。请稍后重试，或选择退出。", true);
    }
    void setState(Phase p) {
        phase = p;
        hits.clear();
        key = over = press = 0;
        power();
        edits();
        updateTray();
        redraw();
    }
    void queue() {
        next = GetTickCount64() + 1000 * recovery.delay();
        setState(Phase::Waiting);
    }
    void stop() {
        recovery.clear();
        resumeSession = retryOnWake = false;
        if (session) {
            campusStop(session);
            setState(Phase::Stopping);
        } else
            setState(Phase::Idle);
    }
    void suspend() {
        if (sleeping)
            return;
        sleeping = true;
        resumeSession = online() && opts.v[Wake];
        retryOnWake = false;
        recovery.clear();
        if (session) {
            campusStop(session);
            setState(Phase::Stopping);
        } else
            setState(Phase::Idle);
    }
    void wake() {
        if (!sleeping)
            return;
        sleeping = false;
        if (resumeSession && opts.v[Wake] && !active.key.empty()) {
            recovery.begin(active.key);
            if (session)
                retryOnWake = true;
            else
                queue();
        }
        resumeSession = false;
    }
    void start(bool autoMode) {
        if (session || closing || sleeping)
            return;
        if (!autoMode) {
            recovery.clear();
            syncNetwork();
        }
        Str u = getText(user), p = getText(pass);
        Str problem;
        if (!validInput(u, 36) || !validInput(p, 16))
            problem = L"请填写校园网账号（不含邮箱后缀，最多 36 位）和密码（最多 16 "
                      L"位），仅支持英文字符、数字及英文符号。";
        else if (!current.local)
            problem = opts.manual.empty() ? L"未找到可用的网卡，请先接入校园网。"
                                          : L"所选网卡未连接，请接入网络或改为自动选择。";
        else if (autoMode && (recovery.network.empty() || current.key != recovery.network))
            problem = L"当前网段与上次连接不一致，请手动登录。";
        if (!problem.empty()) {
            wipe(p);
            recovery.clear();
            setState(Phase::Idle);
            say(problem, true);
            return;
        }
        active = current;
        signedUser = u;
        automatic = autoMode;
        std::string password(p.begin(), p.end());
        wipe(p);
        session = campusCreate(std::string(u.begin(), u.end()).c_str(), password.c_str(),
                               std::string(active.mac.begin(), active.mac.end()).c_str());
        SecureZeroMemory(password.data(), password.size());
        if (!session) {
            recovery.clear();
            setState(Phase::Idle);
            say(L"无法初始化连接，请核对账号和网卡。", true);
            return;
        }
        setState(Phase::Starting);
        try {
            pendingAddress.store(0);
            pendingResult.store(-1);
            worker = std::thread([this, s = session, w = h, address = active.local]() {
                loginAddress = address;
                int reason = campusRun(s, this, [](void *param, const char *addr) {
                    auto self = static_cast<Window *>(param);
                    self->pendingAddress.store(inet_addr(addr));
                    PostMessageW(self->h, WM_AUTH, 0, 0);
                });
                pendingResult.store(reason);
                PostMessageW(w, WM_DONE, 0, 0);
            });
        } catch (...) {
            campusFree(session);
            session = nullptr;
            recovery.clear();
            setState(Phase::Idle);
            say(L"无法创建连接任务。", true);
        }
    }
    void connected(unsigned long address) {
        if (!session || phase != Phase::Starting || sleeping)
            return;
        wchar_t ipbuf[48] = {};
        IN_ADDR addr{};
        addr.s_addr = address;
        InetNtopW(AF_INET, &addr, ipbuf, 48);
        ip = ipbuf;
        recovery.clear();
        since = GetTickCount64();
        setState(Phase::Online);
        if (!automatic) {
            if (opts.v[Remember]) {
                Str p = getText(pass);
                bool ok = storeLogin(signedUser, p);
                wipe(p);
                if (ok)
                    ok = setStr(AppKey, L"TrustedNetwork", active.key);
                if (ok)
                    opts.trusted = active.key;
                else {
                    opts.set(Auto, false);
                    opts.set(Remember, false);
                    CredDeleteW(Target, CRED_TYPE_GENERIC, 0);
                    say(L"已连接，但无法保存凭据。已关闭自动登录。", true);
                }
            }
            if (!opts.v[NoWeb])
                ShellExecuteW(h, L"open", L"http://login.jlu.edu.cn/notice.php", nullptr, nullptr,
                              SW_SHOWNORMAL);
        }
    }
    void finish(int reason) {
        if (!session)
            return;
        if (worker.joinable())
            worker.join();
        campusFree(session);
        session = nullptr;
        bool stopped = phase == Phase::Stopping || sleeping;
        bool dropped = online();
        if (retryOnWake) {
            retryOnWake = false;
            queue();
            return;
        }
        if (!stopped && !dropped && recovery.retry(reason)) {
            queue();
            return;
        }
        recovery.clear();
        setState(Phase::Idle);
        if (!stopped && reason != OFF_USER_LOGOUT) {
            if (reason == OFF_WRONG_PASS)
                opts.set(Auto, false);
            if (!IsWindowVisible(h) && dropped) {
                auto data = tray;
                data.uFlags = NIF_INFO;
                data.dwInfoFlags = NIIF_INFO;
                wcscpy(data.szInfoTitle, L"吉大校园网");
                wcscpy(data.szInfo, L"校园网连接已中断，请打开面板重新登录。");
                Shell_NotifyIconW(NIM_MODIFY, &data);
            } else
                say(errorMessage(reason), true);
        }
    }
    void receive() {
        if (!session)
            return;
        const int reason = pendingResult.exchange(-1);
        const auto address = pendingAddress.exchange(0);
        if (address)
            connected(address);
        if (reason >= 0)
            finish(reason);
    }
    void tick() {
        receive();
        ULONGLONG now = GetTickCount64();
        if (!installed && now - lastTrayAttempt > 6000) {
            lastTrayAttempt = now;
            updateTray();
        }
        if (phase == Phase::Waiting && now >= next && !sleeping) {
            syncNetwork();
            auto result = recovery.tick(current.key);
            if (result == Recovery::Expired) {
                stop();
                say(L"未匹配到原校园网，请手动连接。");
            } else if (result == Recovery::Connect)
                start(true);
            else
                next = now + 2000;
        }
        if (!IsWindowVisible(h))
            return;
        if (idle() && page == Page::Home && now - lastUpdate >= 6000) {
            syncNetwork();
            redraw();
        }
        if (online() && page == Page::Home)
            redraw();
        if (!notice.empty() && now >= noticeEnd) {
            notice.clear();
            redraw();
        }
    }
    ULONGLONG lastTrayAttempt = 0;
    void change(int pref) {
        bool newValue = !opts.v[pref];
        if (pref == Remember && !newValue) {
            if (!CredDeleteW(Target, CRED_TYPE_GENERIC, 0) && GetLastError() != ERROR_NOT_FOUND) {
                say(L"无法从 Windows 凭据管理器移除已保存的密码。", true);
                return;
            }
            opts.set(Auto, false);
            opts.trusted.clear();
            setStr(AppKey, L"TrustedNetwork", L"");
        }
        if (pref == Auto && !opts.v[Remember])
            return;
        if (!opts.set(pref, newValue))
            say(L"无法保存此设置，请检查 Windows 账户权限。", true);
        if (pref == Wake && !opts.v[Wake] && phase == Phase::Waiting)
            stop();
        power();
        redraw();
    }
    void choose(const Str &mac) {
        if (!idle()) {
            say(L"请先断开连接再切换网卡");
            return;
        }
        if (mac != opts.manual) {
            if (!setStr(AppKey, L"Adapter", mac)) {
                say(L"无法保存网卡选择。", true);
                return;
            }
            opts.manual = mac;
            opts.trusted.clear();
            setStr(AppKey, L"TrustedNetwork", L"");
        }
        syncNetwork();
        navigate(previous);
    }
    void copy(const Str &s) { say(copyText(h, s) ? L"已复制到剪贴板" : L"无法复制，请重试"); }
    void click(int id) {
        if (!id)
            return;
        if (id >= Device) {
            if ((size_t)(id - Device) < cards.size())
                choose(cards[id - Device].mac);
            return;
        }
        if (id >= Opt && id < Opt + PrefCount) {
            change(id - Opt);
            return;
        }
        switch (id) {
        case Config:
            navigate(Page::Settings);
            break;
        case Close:
            hide();
            break;
        case Back:
            navigate(page == Page::Settings ? Page::Home : previous);
            break;
        case EyeBtn:
            secret(!revealed);
            SetFocus(pass);
            redraw();
            break;
        case Network:
            navigate(Page::Nic);
            break;
        case ActionButton:
            if (idle())
                start(false);
            else
                stop();
            break;
        case CopyIP:
            copy(ip);
            break;
        case Help:
            navigate(Page::Guide);
            break;
        case About:
            navigate(Page::About);
            break;
        case Refresh:
            syncNetwork();
            offset = 0;
            redraw();
            break;
        case CopyMAC:
            copy(online() ? active.mac : current.mac);
            break;
        case AutoCard:
            choose(L"");
            break;
        case Next:
            if (offset + 3 < (int)cards.size())
                offset += 3;
            redraw();
            break;
        case Prev:
            offset = std::max(0, offset - 3);
            redraw();
            break;
        case Website:
            ShellExecuteW(h, L"open", L"https://ip.jlu.edu.cn/pay/", nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case Support:
            ShellExecuteW(h, L"open", L"https://nic.jlu.edu.cn/info/1018/1785.htm", nullptr, nullptr,
                          SW_SHOWNORMAL);
            break;
        case Quit:
            DestroyWindow(h);
            break;
        }
    }
#include "Views.inc"
    void paint() {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rect;
        GetClientRect(h, &rect);
        int w = rect.right, ht = rect.bottom;
        HDC buffer = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, w, ht);
        auto old = SelectObject(buffer, bmp);
        {
            Draw d(buffer, scale, assets, dark, hits, over, key);
            switch (page) {
            case Page::Home:
                drawHome(d);
                break;
            case Page::Settings:
                drawSettings(d);
                break;
            case Page::Nic:
                drawNic(d);
                break;
            default:
                drawInfo(d);
            }
            if (!notice.empty()) {
                d.box(20, 355, 308, 33, 6, 0x182636);
                d.text(notice, 24, 355, 300, 33, 13, 0xffffff, false, 1);
            }
            d.box(0, 0, 348, 1, 0, d.p.line);
            d.box(0, 451, 348, 1, 0, d.p.line);
            d.box(0, 0, 1, 452, 0, d.p.line);
            d.box(347, 0, 1, 452, 0, d.p.line);
        }
        BitBlt(dc, 0, 0, w, ht, buffer, 0, 0, SRCCOPY);
        SelectObject(buffer, old);
        DeleteObject(bmp);
        DeleteDC(buffer);
        EndPaint(h, &ps);
    }
    int hit(LPARAM l) {
        int x = (int)floor(GET_X_LPARAM(l) / scale), y = (int)floor(GET_Y_LPARAM(l) / scale);
        for (auto &v : hits)
            if (v.contains(x, y))
                return v.id;
        return 0;
    }
    void trayMenu() {
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, 1, L"打开吉大校园网");
        AppendMenuW(menu, MF_STRING, 2, L"设置");
        if (!idle())
            AppendMenuW(menu, MF_STRING, 3, online() ? L"断开连接" : L"取消连接");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, 4, L"退出");
        POINT pt;
        GetCursorPos(&pt);
        SetForegroundWindow(h);
        int id =
            TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, h, nullptr);
        DestroyMenu(menu);
        PostMessageW(h, WM_NULL, 0, 0);
        if (id == 1 || id == 2) {
            navigate(id == 1 ? Page::Home : Page::Settings);
            show();
        } else if (id == 3)
            stop();
        else if (id == 4)
            DestroyWindow(h);
    }
    void keyboardTab(bool reverse) {
        std::vector<int> order;
        if (editing()) {
            order.push_back(-1);
            order.push_back(-2);
        }
        for (auto &v : hits)
            if (std::find(order.begin(), order.end(), v.id) == order.end())
                order.push_back(v.id);
        if (order.empty())
            return;
        int pos = GetFocus() == user ? -1 : GetFocus() == pass ? -2 : key;
        auto i = std::find(order.begin(), order.end(), pos);
        int j = i == order.end()
                    ? (reverse ? (int)order.size() - 1 : 0)
                    : ((int)(i - order.begin()) + (reverse ? -1 : 1) + (int)order.size()) % (int)order.size();
        key = order[j];
        SetFocus(key == -1 ? user : key == -2 ? pass : h);
        redraw();
    }
    bool keyboard(MSG &msg) {
        if (msg.message != WM_KEYDOWN || !(msg.hwnd == h || msg.hwnd == user || msg.hwnd == pass))
            return false;
        if (msg.wParam == VK_ESCAPE) {
            click(page == Page::Home ? Close : Back);
            return true;
        }
        if (msg.wParam == VK_TAB) {
            keyboardTab(GetKeyState(VK_SHIFT) < 0);
            return true;
        }
        if (msg.wParam == 'A' && GetKeyState(VK_CONTROL) < 0 && msg.hwnd != h) {
            SendMessageW(msg.hwnd, EM_SETSEL, 0, -1);
            return true;
        }
        if (msg.hwnd == h && key > 0 && (msg.wParam == VK_RETURN || msg.wParam == VK_SPACE)) {
            click(key);
            return true;
        }
        if (msg.wParam == VK_RETURN && editing()) {
            start(false);
            return true;
        }
        return false;
    }
    bool create() {
        scale = GetDpiForWindow(h) / 96.f;
        opts.load();
        user = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, h,
                               (HMENU)501, module, nullptr);
        pass = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | ES_PASSWORD, 0, 0, 0,
                               0, h, (HMENU)502, module, nullptr);
        if (!user || !pass)
            return false;
        SendMessageW(user, EM_SETCUEBANNER, TRUE, (LPARAM)L"校园网账号");
        SendMessageW(pass, EM_SETCUEBANNER, TRUE, (LPARAM)L"密码");
        SendMessageW(user, EM_SETLIMITTEXT, 128, 0);
        SendMessageW(pass, EM_SETLIMITTEXT, 128, 0);
        theme();
        layout();
        secret(false);
        syncNetwork();
        edits();
        updateTray();
        if (!SetTimer(h, 1, 1000, nullptr))
            return false;
        if (opts.v[Remember]) {
            if (restoreLogin(user, pass)) {
                if (opts.v[Auto] && !opts.trusted.empty()) {
                    signedUser = getText(user);
                    recovery.begin(opts.trusted);
                    queue();
                }
            } else {
                opts.set(Auto, false);
                opts.set(Remember, false);
            }
        }
        return true;
    }
    void shutdown() {
        if (closing)
            return;
        closing = true;
        KillTimer(h, 1);
        if (installed)
            Shell_NotifyIconW(NIM_DELETE, &tray);
        if (tray.hIcon)
            DestroyIcon(tray.hIcon);
        if (session)
            campusStop(session);
        if (worker.joinable())
            worker.join();
        if (session)
            campusFree(session);
        session = nullptr;
        SetThreadExecutionState(ES_CONTINUOUS);
        if (font)
            DeleteObject(font);
        if (inputBrush)
            DeleteObject(inputBrush);
    }
    LRESULT event(UINT m, WPARAM wp, LPARAM lp) {
        if (restart && m == restart) {
            installed = false;
            updateTray();
            return 0;
        }
        switch (m) {
        case WM_CREATE:
            return create() ? 0 : -1;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            paint();
            return 0;
        case WM_CTLCOLOREDIT: {
            Palette p = dark ? night : day;
            SetTextColor((HDC)wp, colorRef(p.fg));
            SetBkColor((HDC)wp, colorRef(p.card));
            return (LRESULT)inputBrush;
        }
        case WM_COMMAND:
            if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) {
                key = 0;
                redraw();
            }
            return 0;
        case WM_DPICHANGED: {
            scale = HIWORD(wp) / 96.f;
            auto r = (RECT *)lp;
            SetWindowPos(h, nullptr, r->left, r->top, px(348), px(452), SWP_NOZORDER | SWP_NOACTIVATE);
            layout();
            updateTray();
            redraw();
            return 0;
        }
        case WM_SETTINGCHANGE:
        case WM_THEMECHANGED:
            theme();
            updateTray();
            return 0;
        case WM_MOUSEMOVE: {
            int id = hit(lp);
            if (id != over) {
                over = id;
                redraw();
            }
            TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
            TrackMouseEvent(&tr);
            SetCursor(LoadCursorW(nullptr, id ? IDC_HAND : IDC_ARROW));
            return 0;
        }
        case WM_MOUSELEAVE:
            over = 0;
            redraw();
            return 0;
        case WM_LBUTTONDOWN: {
            press = hit(lp);
            key = 0;
            if (press)
                SetCapture(h);
            else if (GET_Y_LPARAM(lp) < px(49)) {
                POINT pt;
                GetCursorPos(&pt);
                SendMessageW(h, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(pt.x, pt.y));
            } else
                SetFocus(h);
            return 0;
        }
        case WM_LBUTTONUP: {
            int id = press;
            press = 0;
            if (GetCapture() == h)
                ReleaseCapture();
            if (id && hit(lp) == id)
                click(id);
            return 0;
        }
        case WM_CAPTURECHANGED:
            press = 0;
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE && revealed) {
                secret(false);
                redraw();
            }
            return 0;
        case WM_TRAY:
            if (lp == WM_RBUTTONUP)
                trayMenu();
            else if (lp == WM_LBUTTONUP || lp == NIN_BALLOONUSERCLICK) {
                if (IsWindowVisible(h) && lp == WM_LBUTTONUP)
                    hide();
                else
                    show();
            }
            return 0;
        case WM_REOPEN:
            show();
            return 0;
        case WM_AUTH:
        case WM_DONE:
            receive();
            return 0;
        case WM_TIMER:
            if (wp == 1)
                tick();
            return 0;
        case WM_POWERBROADCAST:
            if (wp == PBT_APMSUSPEND)
                suspend();
            else if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND)
                wake();
            power();
            redraw();
            return TRUE;
        case WM_CLOSE:
            hide();
            return 0;
        case WM_QUERYENDSESSION:
            return TRUE;
        case WM_ENDSESSION:
            if (wp)
                shutdown();
            return 0;
        case WM_DESTROY:
            shutdown();
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(h, m, wp, lp);
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
        Window *self = (Window *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) {
            self = (Window *)((CREATESTRUCTW *)lp)->lpCreateParams;
            self->h = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)self);
        }
        if (self && !self->closing)
            return self->event(m, wp, lp);
        return DefWindowProcW(h, m, wp, lp);
    }
    int run() {
        WNDCLASSEXW cls{};
        cls.cbSize = sizeof(cls);
        cls.hInstance = module;
        cls.lpfnWndProc = proc;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.hIcon = LoadIconW(module, MAKEINTRESOURCEW(1));
        cls.lpszClassName = ClassName;
        cls.style = CS_DROPSHADOW;
        if (!RegisterClassExW(&cls))
            return 1;
        scale = GetDpiForSystem() / 96.f;
        if (!CreateWindowExW(WS_EX_TOOLWINDOW, ClassName, Title, WS_POPUP | WS_CLIPCHILDREN | WS_SYSMENU, 0,
                             0, px(348), px(452), nullptr, nullptr, module, this)) {
            shutdown();
            MessageBoxW(nullptr, L"未能创建吉大校园网窗口。", Title, MB_ICONERROR);
            return 1;
        }
        if (!installed || !startup || !opts.v[Quiet])
            show();
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (!keyboard(msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        shutdown();
        return 0;
    }
};
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmd, int) {
    HANDLE one = CreateMutexW(nullptr, FALSE, L"Local\\JLU.Campus.Windows.2");
    if (!one)
        return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(ClassName, Title);
        if (other) {
            DWORD pid;
            GetWindowThreadProcessId(other, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(other, WM_REOPEN, 0, 0);
        }
        CloseHandle(one);
        return 0;
    }
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        CloseHandle(one);
        return 1;
    }
    auto co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX cc{sizeof(cc), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&cc);
    gp::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    int rc = 1;
    if (gp::GdiplusStartup(&token, &input, nullptr) == gp::Ok) {
        {
            Window app;
            app.startup = cmd && wcscmp(cmd, L"--startup") == 0;
            rc = app.run();
        }
        gp::GdiplusShutdown(token);
    }
    if (SUCCEEDED(co))
        CoUninitialize();
    WSACleanup();
    CloseHandle(one);
    return rc;
}
