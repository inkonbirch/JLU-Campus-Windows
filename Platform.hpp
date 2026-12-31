#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <iphlpapi.h>
#include <wincred.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <vector>
#include <thread>
#include <memory>
#include <cmath>
#include <cstdio>
#include "Policy.hpp"
#include "Types.hpp"
#include "Native/Bridge.h"
#include "assets/icons.h"
constexpr auto Title = L"JLU Campus";
constexpr auto ClassName = L"JLUCAMPUS.PrivateWindow.2";
constexpr auto AppKey = L"Software\\JLU Campus\\Windows";
constexpr auto RunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto ThemeKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
constexpr auto Target = L"JLU Campus/Windows/CampusLogin";
constexpr UINT WM_TRAY = WM_APP + 11, WM_AUTH = WM_APP + 12, WM_DONE = WM_APP + 13, WM_REOPEN = WM_APP + 14;
constexpr const wchar_t *prefName[] = {L"Remember", L"AutoLogin", L"Resume", L"Keep",
                                       L"ACOnly",   L"Launch",    L"Quiet",  L"NoWeb"};
inline bool flag(const wchar_t *key, const wchar_t *name, bool fallback) {
    DWORD value = 0, len = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_DWORD, nullptr, &value, &len) ==
                   ERROR_SUCCESS
               ? value != 0
               : fallback;
}
inline Str readStr(const wchar_t *key, const wchar_t *name) {
    wchar_t buf[1024] = {};
    DWORD len = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, nullptr, buf, &len) == ERROR_SUCCESS)
        return buf;
    return {};
}
inline bool setStr(const wchar_t *key, const wchar_t *name, const Str &value) {
    return RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value.c_str(),
                           (DWORD)((value.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}
inline Str startupCommand() {
    wchar_t path[1024] = {};
    DWORD n = GetModuleFileNameW(nullptr, path, 1024);
    if (!n || n >= 1024)
        return {};
    return Str(L"\"") + path + L"\" --startup";
}
struct Options {
    bool v[PrefCount] = {false, false, true, false, true, false, false, true};
    Str manual, trusted;
    void load() {
        for (int i = 0; i < PrefCount; i++)
            v[i] = flag(AppKey, prefName[i], v[i]);
        auto cmd = startupCommand();
        v[Launch] = !cmd.empty() && readStr(RunKey, Title) == cmd;
        manual = readStr(AppKey, L"Adapter");
        trusted = readStr(AppKey, L"TrustedNetwork");
        if (!v[Remember])
            v[Auto] = false;
    }
    bool set(int i, bool enabled) {
        DWORD dw = enabled;
        bool ok = false;
        if (i == Launch) {
            auto cmd = startupCommand();
            if (enabled)
                ok = !cmd.empty() && setStr(RunKey, Title, cmd);
            else if (readStr(RunKey, Title) == cmd)
                ok = RegDeleteKeyValueW(HKEY_CURRENT_USER, RunKey, Title) == ERROR_SUCCESS;
        } else
            ok = RegSetKeyValueW(HKEY_CURRENT_USER, AppKey, prefName[i], REG_DWORD, &dw, sizeof(dw)) ==
                 ERROR_SUCCESS;
        if (ok)
            v[i] = enabled;
        return ok;
    }
};
inline void wipe(Str &s) {
    if (!s.empty())
        SecureZeroMemory(s.data(), s.size() * sizeof(wchar_t));
    s.clear();
}
inline bool storeLogin(const Str &u, const Str &p) {
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<wchar_t *>(Target);
    c.UserName = const_cast<wchar_t *>(u.c_str());
    c.CredentialBlobSize = (DWORD)(p.size() * sizeof(wchar_t));
    c.CredentialBlob = (LPBYTE)p.data();
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&c, 0) != 0;
}
inline bool restoreLogin(HWND user, HWND pass) {
    PCREDENTIALW c = nullptr;
    if (!CredReadW(Target, CRED_TYPE_GENERIC, 0, &c))
        return false;
    bool ok = c->UserName && c->CredentialBlob && c->CredentialBlobSize > 0 && c->CredentialBlobSize <= 32 &&
              c->CredentialBlobSize % 2 == 0;
    if (ok) {
        Str password((wchar_t *)c->CredentialBlob, c->CredentialBlobSize / 2);
        ok = validInput(c->UserName, 36) && validInput(password, 16);
        if (ok) {
            SetWindowTextW(user, c->UserName);
            SetWindowTextW(pass, password.c_str());
        }
        wipe(password);
    }
    if (c->CredentialBlob)
        SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize);
    CredFree(c);
    return ok;
}
inline Str getText(HWND h) {
    Str s(GetWindowTextLengthW(h) + 1, L'\0');
    int n = GetWindowTextW(h, s.data(), (int)s.size());
    s.resize(n);
    return s;
}
inline bool copyText(HWND h, const Str &s) {
    if (s.empty() || !OpenClipboard(h))
        return false;
    size_t size = (s.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, size);
    void *ptr = mem ? GlobalLock(mem) : nullptr;
    bool ok = false;
    if (ptr) {
        memcpy(ptr, s.c_str(), size);
        GlobalUnlock(mem);
        ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, mem);
    }
    if (!ok && mem)
        GlobalFree(mem);
    CloseClipboard();
    return ok;
}
inline std::vector<Adapter> adapters() {
    std::vector<Adapter> list;
    ULONG size = 16 * 1024;
    std::vector<unsigned char> mem(size);
    auto a = (IP_ADAPTER_ADDRESSES *)mem.data();
    ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER |
                  GAA_FLAG_INCLUDE_GATEWAYS;
    ULONG e = GetAdaptersAddresses(AF_INET, flags, nullptr, a, &size);
    if (e == ERROR_BUFFER_OVERFLOW) {
        mem.resize(size);
        a = (IP_ADAPTER_ADDRESSES *)mem.data();
        e = GetAdaptersAddresses(AF_INET, flags, nullptr, a, &size);
    }
    if (e != NO_ERROR)
        return list;
    DWORD best = 0;
    GetBestInterface(inet_addr("10.100.61.3"), &best);
    for (; a; a = a->Next) {
        if (a->PhysicalAddressLength != 6 || a->OperStatus != IfOperStatusUp ||
            (a->IfType != IF_TYPE_ETHERNET_CSMACD && a->IfType != IF_TYPE_IEEE80211))
            continue;
        auto m = a->PhysicalAddress;
        if ((m[0] & 1) || !(m[0] | m[1] | m[2] | m[3] | m[4] | m[5]))
            continue;
        wchar_t mac[18];
        swprintf(mac, 18, L"%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
        uint32_t gateway = 0;
        for (auto g = a->FirstGatewayAddress; g; g = g->Next) {
            if (g->Address.lpSockaddr && g->Address.lpSockaddr->sa_family == AF_INET) {
                gateway = ntohl(((sockaddr_in *)g->Address.lpSockaddr)->sin_addr.s_addr);
                break;
            }
        }
        for (auto u = a->FirstUnicastAddress; u; u = u->Next) {
            if (!u->Address.lpSockaddr || u->Address.lpSockaddr->sa_family != AF_INET ||
                u->DadState != IpDadStatePreferred)
                continue;
            auto ip = ((sockaddr_in *)u->Address.lpSockaddr)->sin_addr.s_addr;
            auto host = ntohl(ip);
            if (!host || host >> 24 == 127 || host >> 16 == 0xa9fe)
                continue;
            Adapter d{a->FriendlyName ? a->FriendlyName : L"网络", mac,
                      networkKey(mac, host, u->OnLinkPrefixLength, gateway), ip,
                      a->IfType == IF_TYPE_IEEE80211};
            if (a->IfIndex == best)
                list.insert(list.begin(), d);
            else
                list.push_back(d);
            break;
        }
    }
    return list;
}
inline Adapter selectAdapter(const std::vector<Adapter> &list, const Str &manual) {
    for (const auto &d : list)
        if (manual.empty() || manual == d.mac)
            return d;
    return {};
}
inline Str errorMessage(int code) {
    switch (code) {
    case OFF_WRONG_PASS:
        return L"账号或密码有误，请核对后重试。";
    case OFF_CHECK_MAC:
    case OFF_NOT_ON_THIS_MAC:
        return L"网卡地址与登记信息不符。请核对网卡选择与学校绑定记录。";
    case OFF_BIND_FAILED:
        return L"认证端口已被占用，请先退出其他校园网客户端。";
    case OFF_NOT_ON_THIS_IP:
    case OFF_NOT_ON_THIS_IP_MAC:
        return L"请核对学校登记的 IP 地址及网卡。";
    case OFF_SERVER_BUSY:
        return L"认证服务器繁忙，请稍后重试。";
    case OFF_NOT_ENOUGH:
        return L"校园网账户余额不足。";
    case OFF_FREEZE_UP:
        return L"校园网账户已被冻结。";
    case OFF_TOO_MUCH_IP:
        return L"在线设备已达上限，请先断开其他设备。";
    case OFF_MUST_USE_DHCP:
        return L"请将此网卡设为自动获取 IP 地址。";
    case OFF_CHALLENGE_FAILED:
    case OFF_TIMEOUT:
        return L"认证服务器未响应。请确认已接入校园网，并检查网卡选择。";
    default:
        return L"连接失败，请检查校园网和网卡后再试。";
    }
}
