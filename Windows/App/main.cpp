// HKey for Windows: tray icon (V / E), menu, and the UI message loop.
// Modified for HKey by nghoang1288, 2026-11-01 - 2026-12-07:
//   - Rebrand tray/menu/mutex for HKey, wire Macro toggle, skip forced first-run onboarding, and initialize HKey updater.
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <windowsx.h>
#include "Core.h"
#include "Prefs.h"
#include "Macro.h"
#include "Site.h"
#include "Settings.h"
#include "Updater.h"
#include "Emoji.h"
#include "../../Engine/Vietnamese.h"
#include "resource.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")

static const UINT WM_TRAY = WM_APP + 1;
static const UINT WM_HKEY_SETLANG = WM_APP + 2;      // tests: wParam = language (0 English, 1 Vietnamese)
static const UINT WM_HKEY_EMOJI = WM_APP + 5;        // the emoji hotkey, dispatched to UI thread
static const UINT WM_HKEY_SITE_CHANGED = WM_APP + 6;
static const UINT WM_HKEY_ASYNC = WM_APP + 7;        // async tray/prefs/log flush from hook thread
static const UINT TIMER_FLUSH = 1, TIMER_SITE = 2;
enum { ID_VIET = 100, ID_ENG, ID_SETTINGS, ID_AUTOSWITCH, ID_MACROTOGGLE, ID_UPDATE, ID_LOGTOGGLE, ID_LOG, ID_ABOUT, ID_QUIT, ID_GUIDE, ID_FEEDBACK };

static HWND _hwnd; static NOTIFYICONDATAW _nid = {};
static HICON _iconV, _iconE;
static bool _justDblClick = false;
static UINT _wmTaskbarCreated = 0;

/// Draws the tray glyph: a rounded square with a V or E cut out, sized to SM_CXSMICON.
static HICON makeIcon(wchar_t letter, bool dark) {
    int S = GetSystemMetrics(SM_CXSMICON);
    if (S < 16) S = 16;
    if (S < 32) S = 32; // keep crisp alpha mask downscaling for 16px/24px/32px trays
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = S; bi.bmiHeader.biHeight = -S; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr; HBITMAP color = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(dc, color);
    DWORD* px = (DWORD*)bits; for (int i = 0; i < S * S; i++) px[i] = 0;
    COLORREF fg = dark ? RGB(255, 255, 255) : RGB(0, 0, 0);
    HBRUSH b = CreateSolidBrush(fg); HPEN p = CreatePen(PS_NULL, 0, 0);
    HGDIOBJ oldB = SelectObject(dc, b); HGDIOBJ oldP = SelectObject(dc, p);
    RoundRect(dc, 2, 3, S - 2, S - 3, 10, 10);
    HFONT f = CreateFontW(-(S * 22 / 32), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HGDIOBJ oldF = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(1, 2, 3));
    RECT r = {0, 1, S, S}; DrawTextW(dc, &letter, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    for (int i = 0; i < S * S; i++) { DWORD c = px[i] & 0xFFFFFF; if (c == 0x030201) px[i] = 0; else if (c != 0) px[i] |= 0xFF000000; else px[i] = 0; }
    SelectObject(dc, oldF); SelectObject(dc, oldB); SelectObject(dc, oldP); SelectObject(dc, old);
    DeleteObject(f); DeleteObject(b); DeleteObject(p); DeleteDC(dc);
    HBITMAP mask = CreateBitmap(S, S, 1, 1, nullptr);
    ICONINFO ii = {TRUE, 0, 0, mask, color}; HICON h = CreateIconIndirect(&ii);
    DeleteObject(mask); DeleteObject(color); return h;
}

static bool darkTaskbar() {
    HKEY h; DWORD v = 1, s = sizeof(v);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &h) == ERROR_SUCCESS) { RegQueryValueExW(h, L"SystemUsesLightTheme", nullptr, nullptr, (LPBYTE)&v, &s); RegCloseKey(h); }
    return v == 0;
}

static void updateTray(int lang) {
    _nid.hIcon = lang ? _iconV : _iconE;
    wcscpy_s(_nid.szTip, lang ? L"HKey – Tiếng Việt" : L"HKey – English");
    Shell_NotifyIconW(NIM_MODIFY, &_nid);
}

static void toggle(const wchar_t* key, int fallback) { hkey::prefs::setInt(key, !hkey::prefs::getInt(key, fallback)); hkey::core::reloadSettings(); }

static std::wstring hotkeyLabel() {
    int hk = hkey::prefs::getInt(L"SwitchKeyStatus", 0); if (!hk) hk = 0x7A000206;
    std::wstring t; if (hk & 0x100) t += L"Ctrl+"; if (hk & 0x200) t += L"Alt+"; if (hk & 0x800) t += L"Shift+"; if (hk & 0x400) t += L"Win+";
    int k = hk & 0xFF; if (k != 0xFE) { unsigned short ch = keyCodeToCharacter((unsigned int)(k | 0x10000)); if (k == 49) t += L"Space"; else if (ch) t += (wchar_t)ch; } else if (!t.empty()) t.pop_back();
    return t;
}

static void showMenu() {
    using namespace hkey;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (core::language() ? MF_CHECKED : 0), ID_VIET, (L"Tiếng Việt\t" + hotkeyLabel()).c_str());
    AppendMenuW(m, MF_STRING | (prefs::getInt(L"AutoSwitchByTyping", 1) ? MF_CHECKED : 0), ID_AUTOSWITCH, L"Tự chuyển Anh/Việt");
    AppendMenuW(m, MF_STRING | (prefs::getInt(L"UseMacro", 1) ? MF_CHECKED : 0), ID_MACROTOGGLE, L"Bật gõ tắt");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_SETTINGS, L"Mở HKey…");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_GUIDE, L"Hướng dẫn…");
    AppendMenuW(m, MF_STRING, ID_FEEDBACK, L"Góp ý & Báo lỗi…");
    AppendMenuW(m, MF_STRING, ID_UPDATE, L"Kiểm tra cập nhật…");
    AppendMenuW(m, MF_STRING, ID_ABOUT, L"Giới thiệu HKey");
    HMENU dbg = CreatePopupMenu();
    AppendMenuW(dbg, MF_STRING | (prefs::getInt(L"TypingLogEnabled", 0) ? MF_CHECKED : 0), ID_LOGTOGGLE, L"Ghi nhật ký gõ");
    AppendMenuW(dbg, MF_STRING | (prefs::getInt(L"TypingLogEnabled", 0) ? 0 : MF_GRAYED), ID_LOG, L"Xem nhật ký gõ…");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)dbg, L"Gỡ lỗi");
    AppendMenuW(m, MF_STRING, ID_QUIT, L"Thoát HKey");
    POINT pt; GetCursorPos(&pt); SetForegroundWindow(_hwnd);
    TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, _hwnd, nullptr);
    DestroyMenu(m);
}

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    using namespace hkey;
    if (_wmTaskbarCreated && msg == _wmTaskbarCreated) {
        _nid.hIcon = core::language() ? _iconV : _iconE;
        Shell_NotifyIconW(NIM_ADD, &_nid);
        return 0;
    }
    switch (msg) {
    case WM_TRAY:
        if (LOWORD(lp) == WM_LBUTTONUP) {
            if (_justDblClick) {
                _justDblClick = false;
            } else {
                core::setLanguageByUser(!core::language());
            }
        } else if (LOWORD(lp) == WM_LBUTTONDBLCLK) {
            _justDblClick = true;
            core::setLanguageByUser(!core::language());
            ui::showSettings(GetModuleHandleW(nullptr), false);
        } else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) {
            showMenu();
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_VIET: core::setLanguageByUser(!core::language()); break;
        case ID_AUTOSWITCH: toggle(L"AutoSwitchByTyping", 1); break;
        case ID_MACROTOGGLE: toggle(L"UseMacro", 1); macro::setEnabled(prefs::getInt(L"UseMacro", 1) != 0); break;
        case ID_SETTINGS: ui::showSettings(GetModuleHandleW(nullptr), false); break;
        case ID_FEEDBACK: ShellExecuteW(nullptr, L"open", L"https://github.com/nghoang1288/HKey/issues/new", nullptr, nullptr, SW_SHOW); break;
        case ID_UPDATE: updater::checkNow(h); break;
        case ID_ABOUT: ui::showAbout(GetModuleHandleW(nullptr)); break;
        case ID_GUIDE: ui::showOnboarding(GetModuleHandleW(nullptr)); break;
        case ID_LOGTOGGLE: toggle(L"TypingLogEnabled", 0); break;
        case ID_LOG: ui::showTypingLog(GetModuleHandleW(nullptr)); break;
        case ID_QUIT: updater::installPendingAndQuit(); DestroyWindow(h); break;
        }
        return 0;
    case WM_APP + 3: ui::showSettings(GetModuleHandleW(nullptr), false); return 0;
    case updater::WM_UPDATER: updater::onEvent(wp, lp); return 0;
    case WM_HKEY_SETLANG: core::setLanguageQuiet((int)wp); return 1;
    case WM_HKEY_EMOJI: emoji::toggle(); return 0;
    case WM_HKEY_SITE_CHANGED:
        if (hkey::prefs::getInt(L"SmartSwitchPerSite", 1)) {
            hkey::core::onSiteChanged(hkey::site::currentHost());
        } else {
            hkey::core::onSiteChanged(L"");
        }
        return 0;
    case WM_HKEY_ASYNC:
        core::processUiAsyncNotifications();
        return 0;
    case WM_TIMER:
        if (wp == TIMER_FLUSH) core::flushTypingLog();
        else if (wp == TIMER_SITE) {
            macro::reloadIfModified();
            hkey::site::poll();
        }
        return 0;
    case WM_SETTINGCHANGE:
        if (!lp || wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") == 0) {
            bool dark = darkTaskbar();
            DestroyIcon(_iconV); DestroyIcon(_iconE);
            _iconV = makeIcon(L'V', dark); _iconE = makeIcon(L'E', dark);
            updateTray(core::language());
        }
        return 0;
    case WM_POWERBROADCAST:
        if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND) {
            core::resyncModifiers();
            core::resetTyping();
        }
        return TRUE;
    case WM_ENDSESSION:
        if (wp) {
            core::stop();
            Shell_NotifyIconW(NIM_DELETE, &_nid);
        }
        return 0;
    case WM_DESTROY:
        core::stop();
        Shell_NotifyIconW(NIM_DELETE, &_nid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR cmdLine, int) {
    int updateRc = hkey::updater::handleUpdateCommandLine(cmdLine);
    if (updateRc >= 0) return updateRc;

    HANDLE single = CreateMutexW(nullptr, TRUE, L"Local\\HKeyRunning");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND t = FindWindowW(L"HKeyTray", nullptr);
        if (t) { DWORD pid = 0; GetWindowThreadProcessId(t, &pid); AllowSetForegroundWindow(pid); PostMessageW(t, WM_APP + 3, 0, 0); }
        if (single) CloseHandle(single);
        return 0;
    }

    hkey::prefs::migrateFromOpenKey();
    if (hkey::updater::installPendingAtLaunch()) {
        if (single) CloseHandle(single);
        return 0;
    }

    _wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = inst; wc.lpszClassName = L"HKeyTray"; wc.style = CS_DBLCLKS;
    RegisterClassW(&wc);
    _hwnd = CreateWindowExW(0, L"HKeyTray", L"HKey", 0, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    hkey::site::setNotificationWindow(_hwnd, WM_HKEY_SITE_CHANGED);
    hkey::core::setUiNotificationWindow(_hwnd, WM_HKEY_ASYNC);

    bool dark = darkTaskbar();
    _iconV = makeIcon(L'V', dark); _iconE = makeIcon(L'E', dark);

    _nid.cbSize = sizeof(_nid); _nid.hWnd = _hwnd; _nid.uID = 1; _nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    _nid.uCallbackMessage = WM_TRAY; _nid.hIcon = _iconV;
    wcscpy_s(_nid.szTip, L"HKey – Tiếng Việt");
    Shell_NotifyIconW(NIM_ADD, &_nid);

    hkey::core::setLanguageObserver([](int lang) { updateTray(lang); hkey::ui::languageChanged(lang); });
    hkey::core::setEmojiHotkeyHandler([] { PostMessageW(_hwnd, WM_HKEY_EMOJI, 0, 0); });
    hkey::core::start();
    hkey::emoji::install(inst);
    updateTray(hkey::core::language());
    hkey::updater::start(_hwnd);

    SetTimer(_hwnd, TIMER_FLUSH, 5000, nullptr);
    SetTimer(_hwnd, TIMER_SITE, 1000, nullptr);

    if (!hkey::prefs::has(L"Onboarded")) {
        hkey::prefs::setInt(L"Onboarded", 1);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (single) CloseHandle(single);
    return 0;
}
