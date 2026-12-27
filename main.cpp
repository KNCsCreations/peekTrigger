#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>

#include "i18n.h"
#include "config.h"
#include "monitors.h"
#include "capture_dxgi.h"

#ifndef WDA_NONE
#define WDA_NONE 0x00000000
#endif
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif

// Window classes & IDs
static const wchar_t* kHostClass     = L"MonitorPiP_HostWnd";
static const wchar_t* kPipClass      = L"MonitorPiP_OverlayWnd";
static const wchar_t* kSettingsClass = L"MonitorPiP_SettingsWnd";
static const wchar_t* kMutexName     = L"Local\\MonitorPiP_SingleInstance_v1";

static constexpr UINT WM_TRAYICON       = WM_APP + 1;
static constexpr UINT HOTKEY_ID_TOGGLE  = 1;
static constexpr UINT TIMER_STATUS_ID   = 2;

// Menu command IDs
static constexpr UINT IDM_TOGGLE        = 1001;
static constexpr UINT IDM_RESET_POS     = 1002;
static constexpr UINT IDM_CLICKTHROUGH  = 1003;
static constexpr UINT IDM_TOPMOST       = 1004;
static constexpr UINT IDM_SETTINGS      = 1005;
static constexpr UINT IDM_EXIT          = 1006;
static constexpr UINT IDM_MON_BASE      = 2000; // up to +64
static constexpr UINT IDM_SIZE_BASE     = 2100; // presets

static const int kSizePresets[] = { 240, 320, 400, 520, 640, 800 };

// Settings dialog control IDs
static constexpr int IDC_TAB_MAIN       = 3000;
static constexpr int IDC_CB_SOURCE      = 3001;
static constexpr int IDC_BTN_REFRESH    = 3002;
static constexpr int IDC_CB_TARGET      = 3003;
static constexpr int IDC_EDIT_HOTKEY    = 3004;
static constexpr int IDC_BTN_DEF_HK     = 3005;
static constexpr int IDC_SL_WIDTH       = 3006;
static constexpr int IDC_LBL_WIDTH      = 3007;
static constexpr int IDC_EDIT_MARGIN    = 3008;
static constexpr int IDC_SL_OPACITY     = 3009;
static constexpr int IDC_LBL_OPACITY    = 3010;
static constexpr int IDC_CB_FPS         = 3011;
static constexpr int IDC_CHK_TOPMOST    = 3012;
static constexpr int IDC_CHK_CLICKTHRU  = 3013;
static constexpr int IDC_CHK_CURSOR     = 3014;
static constexpr int IDC_CHK_EXCLUDE    = 3015;
static constexpr int IDC_CHK_AUTOSTART  = 3016;
static constexpr int IDC_LBL_STATUS     = 3017;
static constexpr int IDC_BTN_PREVIEW    = 3018;
static constexpr int IDC_BTN_SAVE       = 3019;
static constexpr int IDC_BTN_CLOSE      = 3020;
static constexpr int IDC_CB_LANG        = 3021;

static constexpr int IDC_TXT_SOURCE     = 3101;
static constexpr int IDC_TXT_TARGET     = 3102;
static constexpr int IDC_TXT_HOTKEY     = 3103;
static constexpr int IDC_TXT_WIDTH      = 3104;
static constexpr int IDC_TXT_OPACITY    = 3105;
static constexpr int IDC_TXT_MARGIN     = 3106;
static constexpr int IDC_TXT_FPS        = 3107;
static constexpr int IDC_TXT_LANG       = 3108;
static constexpr int IDC_SEP_PREVIEW    = 3109;
static constexpr int IDC_SEP_SETTINGS   = 3110;

struct AppState {
    HINSTANCE      hInst = nullptr;
    HICON          hIcon = nullptr;
    HICON          hIconSmall = nullptr;
    HWND           hwndHost = nullptr;
    HWND           hwndPip = nullptr;
    HWND           hwndSettings = nullptr;
    UINT           msgTaskbarCreated = 0;
    UINT           msgOpenSettings = 0;

    AppConfig      cfg;
    std::vector<MonitorInfoEx> monitors;
    MonitorCapture capture;

    bool           pipVisible = false;
    bool           hotkeyOk = false;
    DWORD          hotkeyErr = 0;
    bool           trayAdded = false;
    bool           dragging = false;
    bool           dragMoved = false;
    POINT          dragStartCursor{};
    POINT          dragStartWin{};
    bool           manualMoved = false;
    bool           ignoreNextTrayLBtnUp = false;

    // Settings UI temp state
    bool           syncingUi = false;
    int            activeSettingsTab = 0;
    std::vector<HWND> tab0Ctrls;
    std::vector<HWND> tab1Ctrls;
    HFONT          uiFont = nullptr;
    HFONT          uiFontBold = nullptr;
    UINT           pendingHkMods = 0;
    UINT           pendingHkVk = 0;
    bool           capturingHotkey = false;
    WNDPROC        origHkEditProc = nullptr;
    std::vector<MonitorInfoEx> settingsMonitors;
};

static AppState g;

static const LangPack& Tr() {
    return GetLanguage(g.cfg.language);
}

// Dynamic DPI helper (safe on Win7-Win11)
static UINT GetWindowDpiSafe(HWND hwnd) {
    using GetDpiForWindowFn = UINT (WINAPI*)(HWND);
    static GetDpiForWindowFn fn = nullptr;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        FARPROC p = GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
        memcpy(&fn, &p, sizeof(fn));
    }
    if (fn && hwnd) {
        UINT d = fn(hwnd);
        if (d >= 72) return d;
    }
    HDC dc = GetDC(hwnd);
    UINT dpi = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(hwnd, dc);
    return dpi >= 72 ? dpi : 96;
}

static int DpiScale(int px, UINT dpi) {
    return MulDiv(px, (int)dpi, 96);
}

static void RefreshMonitors() {
    g.monitors = EnumerateMonitors();
}

// Compute PiP pixel height keeping source monitor aspect ratio
static int ComputePipHeight(const MonitorInfoEx& src, int width) {
    int sw = src.width();
    int sh = src.height();
    if (sw <= 0 || sh <= 0) return MulDiv(width, 9, 16);
    int h = (int)((double)width * (double)sh / (double)sw + 0.5);
    if (h < 90) h = 90;
    return h;
}

static void ApplyWindowStylesAndDwm() {
    if (!g.hwndPip) return;

    if (g.cfg.clickThrough && g.dragging) {
        ReleaseCapture();
        g.dragging = false;
        g.dragMoved = false;
    }

    LONG_PTR ex = GetWindowLongPtrW(g.hwndPip, GWL_EXSTYLE);
    ex |= WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE;
    if (g.cfg.clickThrough) ex |= WS_EX_TRANSPARENT;
    else                    ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongPtrW(g.hwndPip, GWL_EXSTYLE, ex);

    BYTE alpha = (BYTE)MulDiv(g.cfg.opacityPct, 255, 100);
    SetLayeredWindowAttributes(g.hwndPip, 0, alpha, LWA_ALPHA);

    SetWindowDisplayAffinity(g.hwndPip, g.cfg.excludeFromCap ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);

    // Windows 11 rounded corners + subtle border (ignored cleanly on Win10)
    DWORD corner = DWMWCP_ROUND;
    DwmSetWindowAttribute(g.hwndPip, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
    COLORREF borderCol = RGB(76, 88, 108);
    DwmSetWindowAttribute(g.hwndPip, DWMWA_BORDER_COLOR, &borderCol, sizeof(borderCol));

    SetWindowPos(g.hwndPip, g.cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

static void PositionPipBottomRight(bool keepCurrentTopLeft = false) {
    if (!g.hwndPip) return;
    RefreshMonitors();
    if (g.monitors.empty()) return;

    MonitorInfoEx src = ResolveSourceMonitor(g.monitors, g.cfg.sourceDevice);
    MonitorInfoEx dst = ResolveDisplayMonitor(g.monitors, g.cfg.displayMode, g.cfg.displayDevice);

    int w = g.cfg.pipWidth;
    int maxW = (dst.workArea.right - dst.workArea.left) - g.cfg.margin * 2;
    if (maxW > 160 && w > maxW) w = maxW;
    int h = ComputePipHeight(src, w);
    int maxH = (dst.workArea.bottom - dst.workArea.top) - g.cfg.margin * 2;
    if (maxH > 90 && h > maxH) {
        h = maxH;
        w = (int)((double)h * (double)src.width() / (double)(src.height() > 0 ? src.height() : 1) + 0.5);
    }

    int x = dst.workArea.right  - g.cfg.margin - w;
    int y = dst.workArea.bottom - g.cfg.margin - h;

    if (keepCurrentTopLeft && g.manualMoved) {
        RECT cur{};
        GetWindowRect(g.hwndPip, &cur);
        // Anchor bottom-right corner where user dragged it
        x = cur.right - w;
        y = cur.bottom - h;
    }

    SetWindowPos(g.hwndPip, g.cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 x, y, w, h, SWP_NOACTIVATE);
    g.capture.NotifyResize(w, h);
}

static void AddOrUpdateTrayIcon(bool forceAdd = false) {
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g.hwndHost;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = g.hIconSmall ? g.hIconSmall : g.hIcon;

    const LangPack& L = Tr();
    std::wstring hk = FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset);
    swprintf(nid.szTip, 128, L"%ls (%ls) – %ls",
             L.appName, hk.c_str(), g.pipVisible ? L.stateShown : L.stateHidden);

    if (!g.trayAdded || forceAdd) {
        if (Shell_NotifyIconW(NIM_ADD, &nid)) g.trayAdded = true;
    } else {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
}

static void RemoveTrayIcon() {
    if (!g.trayAdded) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g.hwndHost;
    nid.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g.trayAdded = false;
}

static void ShowTrayBalloon(const wchar_t* title, const wchar_t* msg, DWORD flags = NIIF_INFO) {
    if (!g.trayAdded) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g.hwndHost;
    nid.uID = 1;
    nid.uFlags = NIF_INFO;
    wcsncpy(nid.szInfoTitle, title, 63);
    wcsncpy(nid.szInfo, msg, 255);
    nid.dwInfoFlags = flags;
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void RegisterGlobalHotkey() {
    if (!g.hwndHost) return;
    UnregisterHotKey(g.hwndHost, HOTKEY_ID_TOGGLE);
    g.hotkeyOk = false;
    g.hotkeyErr = 0;
    if (g.cfg.hotkeyVk == 0) return;

    UINT mods = g.cfg.hotkeyMods | MOD_NOREPEAT;
    if (RegisterHotKey(g.hwndHost, HOTKEY_ID_TOGGLE, mods, g.cfg.hotkeyVk)) {
        g.hotkeyOk = true;
    } else {
        g.hotkeyErr = GetLastError();
    }
}

static void UpdateSettingsStatusLabel();
static void SyncSettingsUiFromConfig();

static void ShowPip() {
    RefreshMonitors();
    if (g.monitors.empty()) return;

    g.manualMoved = false;
    ApplyWindowStylesAndDwm();
    PositionPipBottomRight(false);
    ShowWindow(g.hwndPip, SW_SHOWNOACTIVATE);
    g.pipVisible = true;

    MonitorInfoEx src = ResolveSourceMonitor(g.monitors, g.cfg.sourceDevice);
    CaptureParams cp;
    cp.sourceDevice = src.deviceName;
    cp.sourceMonitor = src.handle;
    cp.sourceBounds = src.bounds;
    cp.fps = g.cfg.fps;
    cp.showCursor = g.cfg.showCursor;
    g.capture.Start(g.hwndPip, cp);

    AddOrUpdateTrayIcon();
    UpdateSettingsStatusLabel();
}

static void HidePip() {
    g.capture.Stop();
    if (g.hwndPip) ShowWindow(g.hwndPip, SW_HIDE);
    g.pipVisible = false;
    AddOrUpdateTrayIcon();
    UpdateSettingsStatusLabel();
}

static void TogglePip() {
    if (g.pipVisible) HidePip();
    else ShowPip();
}

static void ApplyConfigLive(bool forceReinitCapture) {
    ClampConfig(g.cfg);
    RefreshMonitors();
    ApplyWindowStylesAndDwm();
    if (g.pipVisible) {
        PositionPipBottomRight(g.manualMoved);
        MonitorInfoEx src = ResolveSourceMonitor(g.monitors, g.cfg.sourceDevice);
        CaptureParams cp;
        cp.sourceDevice = src.deviceName;
        cp.sourceMonitor = src.handle;
        cp.sourceBounds = src.bounds;
        cp.fps = g.cfg.fps;
        cp.showCursor = g.cfg.showCursor;
        g.capture.UpdateParams(cp, forceReinitCapture);
    }
    if (!g.capturingHotkey) {
        RegisterGlobalHotkey();
    }
    AddOrUpdateTrayIcon();
    UpdateSettingsStatusLabel();
}

static void ShowContextMenu(HWND owner) {
    RefreshMonitors();
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    const LangPack& L = Tr();
    std::wstring hk = FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset);
    wchar_t toggleLbl[160];
    swprintf(toggleLbl, 160, g.pipVisible ? L.menuHideFmt : L.menuShowFmt, hk.c_str());
    AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE, toggleLbl);
    SetMenuDefaultItem(hMenu, IDM_TOGGLE, FALSE);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);

    // Source monitor submenu
    HMENU hMon = CreatePopupMenu();
    MonitorInfoEx curSrc = ResolveSourceMonitor(g.monitors, g.cfg.sourceDevice);
    for (size_t i = 0; i < g.monitors.size() && i < 64; ++i) {
        UINT flags = MF_STRING;
        if (_wcsicmp(g.monitors[i].deviceName.c_str(), curSrc.deviceName.c_str()) == 0) {
            flags |= MF_CHECKED;
        }
        AppendMenuW(hMon, flags, IDM_MON_BASE + (UINT)i, g.monitors[i].friendlyLabel(L).c_str());
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hMon, L.menuSourceMonitor);

    // Size submenu
    HMENU hSize = CreatePopupMenu();
    for (size_t i = 0; i < sizeof(kSizePresets) / sizeof(kSizePresets[0]); ++i) {
        wchar_t lbl[64];
        swprintf(lbl, 64, L.menuWidthPxFmt, kSizePresets[i]);
        UINT flags = MF_STRING | ((g.cfg.pipWidth == kSizePresets[i]) ? MF_CHECKED : 0);
        AppendMenuW(hSize, flags, IDM_SIZE_BASE + (UINT)i, lbl);
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hSize, L.menuPreviewSize);

    AppendMenuW(hMenu, MF_STRING | (g.cfg.clickThrough ? MF_CHECKED : 0),
                IDM_CLICKTHROUGH, L.menuClickThrough);
    AppendMenuW(hMenu, MF_STRING | (g.cfg.alwaysOnTop ? MF_CHECKED : 0),
                IDM_TOPMOST, L.menuAlwaysOnTop);
    AppendMenuW(hMenu, MF_STRING, IDM_RESET_POS, L.menuResetPosition);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_SETTINGS, L.menuSettings);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L.menuExit);

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(owner);
    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN,
                              pt.x, pt.y, 0, owner, nullptr);
    PostMessageW(owner, WM_NULL, 0, 0);
    DestroyMenu(hMenu);

    if (cmd == IDM_TOGGLE) {
        TogglePip();
    } else if (cmd == IDM_RESET_POS) {
        g.manualMoved = false;
        if (g.pipVisible) PositionPipBottomRight(false);
    } else if (cmd == IDM_CLICKTHROUGH) {
        g.cfg.clickThrough = !g.cfg.clickThrough;
        SaveConfig(g.cfg);
        ApplyConfigLive(false);
        SyncSettingsUiFromConfig();
    } else if (cmd == IDM_TOPMOST) {
        g.cfg.alwaysOnTop = !g.cfg.alwaysOnTop;
        SaveConfig(g.cfg);
        ApplyConfigLive(false);
        SyncSettingsUiFromConfig();
    } else if (cmd == IDM_SETTINGS) {
        if (g.hwndSettings && IsWindow(g.hwndSettings)) {
            ShowWindow(g.hwndSettings, SW_SHOWNORMAL);
            SetForegroundWindow(g.hwndSettings);
        } else {
            // Defined below
            extern void OpenSettingsWindow();
            OpenSettingsWindow();
        }
    } else if (cmd == IDM_EXIT) {
        DestroyWindow(g.hwndHost);
    } else if (cmd >= IDM_MON_BASE && cmd < IDM_MON_BASE + 64) {
        size_t idx = cmd - IDM_MON_BASE;
        if (idx < g.monitors.size()) {
            g.cfg.sourceDevice = g.monitors[idx].deviceName;
            SaveConfig(g.cfg);
            ApplyConfigLive(true);
            SyncSettingsUiFromConfig();
        }
    } else if (cmd >= IDM_SIZE_BASE && cmd < IDM_SIZE_BASE + 16) {
        size_t idx = cmd - IDM_SIZE_BASE;
        if (idx < sizeof(kSizePresets) / sizeof(kSizePresets[0])) {
            g.cfg.pipWidth = kSizePresets[idx];
            SaveConfig(g.cfg);
            ApplyConfigLive(false);
            SyncSettingsUiFromConfig();
        }
    }
}

// ============================================================================
// Settings window helpers & hotkey recorder
// ============================================================================

static void UpdateSettingsStatusLabel() {
    if (!g.hwndSettings || !IsWindow(g.hwndSettings)) return;

    const LangPack& L = Tr();
    const wchar_t* backendStr = L.backendIdle;
    if (g.pipVisible) {
        switch (g.capture.GetBackend()) {
            case CaptureBackend::DXGI:  backendStr = L.backendDxgi; break;
            case CaptureBackend::GDI:   backendStr = L.backendGdi; break;
            case CaptureBackend::Error: backendStr = L.backendError; break;
            default:                    backendStr = L.backendConnecting; break;
        }
    }

    std::wstring hkStr = FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset);
    wchar_t buf[320];
    if (g.hotkeyOk) {
        swprintf(buf, 320, L.statusActiveFmt, backendStr, hkStr.c_str());
    } else {
        swprintf(buf, 320, L.statusBusyFmt, backendStr, hkStr.c_str());
    }
    SetDlgItemTextW(g.hwndSettings, IDC_LBL_STATUS, buf);
    SetDlgItemTextW(g.hwndSettings, IDC_BTN_PREVIEW,
                    g.pipVisible ? L.btnHidePreview : L.btnShowPreview);
}

static void PopulateMonitorCombos(HWND hwnd, const std::wstring& selectedSrc,
                                  int selectedMode, const std::wstring& selectedDst) {
    const LangPack& L = Tr();
    g.settingsMonitors = EnumerateMonitors();
    HWND cbSrc = GetDlgItem(hwnd, IDC_CB_SOURCE);
    HWND cbDst = GetDlgItem(hwnd, IDC_CB_TARGET);
    SendMessageW(cbSrc, CB_RESETCONTENT, 0, 0);
    SendMessageW(cbDst, CB_RESETCONTENT, 0, 0);

    MonitorInfoEx resolvedSrc = ResolveSourceMonitor(g.settingsMonitors, selectedSrc);
    int srcSel = 0;
    for (size_t i = 0; i < g.settingsMonitors.size(); ++i) {
        std::wstring lbl = g.settingsMonitors[i].friendlyLabel(L);
        SendMessageW(cbSrc, CB_ADDSTRING, 0, (LPARAM)lbl.c_str());
        if (_wcsicmp(g.settingsMonitors[i].deviceName.c_str(), resolvedSrc.deviceName.c_str()) == 0) {
            srcSel = (int)i;
        }
    }
    if (!g.settingsMonitors.empty()) SendMessageW(cbSrc, CB_SETCURSEL, srcSel, 0);

    SendMessageW(cbDst, CB_ADDSTRING, 0, (LPARAM)L.optPrimaryMon);
    SendMessageW(cbDst, CB_ADDSTRING, 0, (LPARAM)L.optCursorMon);
    int dstSel = (selectedMode == 1) ? 1 : 0;
    for (size_t i = 0; i < g.settingsMonitors.size(); ++i) {
        std::wstring lbl = std::wstring(L.optSpecificPrefix) + g.settingsMonitors[i].friendlyLabel(L);
        SendMessageW(cbDst, CB_ADDSTRING, 0, (LPARAM)lbl.c_str());
        if (selectedMode == 2 && _wcsicmp(g.settingsMonitors[i].deviceName.c_str(), selectedDst.c_str()) == 0) {
            dstSel = (int)i + 2;
        }
    }
    SendMessageW(cbDst, CB_SETCURSEL, dstSel, 0);
}

static bool IsTabPageCtrl(HWND ctrl) {
    for (HWND h : g.tab0Ctrls) if (h == ctrl) return true;
    for (HWND h : g.tab1Ctrls) if (h == ctrl) return true;
    return false;
}

static void SwitchSettingsTab(HWND hwnd, int tab) {
    g.activeSettingsTab = (tab == 1) ? 1 : 0;
    int show0 = (g.activeSettingsTab == 0) ? SW_SHOW : SW_HIDE;
    int show1 = (g.activeSettingsTab == 1) ? SW_SHOW : SW_HIDE;
    for (HWND h : g.tab0Ctrls) ShowWindow(h, show0);
    for (HWND h : g.tab1Ctrls) ShowWindow(h, show1);
    HWND hTab = GetDlgItem(hwnd, IDC_TAB_MAIN);
    if (hTab) {
        SetWindowPos(hTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void ApplyLanguageToSettingsUi(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    const LangPack& L = Tr();
    bool prevSync = g.syncingUi;
    g.syncingUi = true;

    SetWindowTextW(hwnd, L.settingsTitle);

    HWND hTab = GetDlgItem(hwnd, IDC_TAB_MAIN);
    if (hTab) {
        TCITEMW tie{};
        tie.mask = TCIF_TEXT;
        tie.pszText = const_cast<wchar_t*>(L.tabPreview);
        TabCtrl_SetItem(hTab, 0, &tie);
        tie.pszText = const_cast<wchar_t*>(L.tabSettings);
        TabCtrl_SetItem(hTab, 1, &tie);
    }

    // Tab 0 (Preview)
    SetDlgItemTextW(hwnd, IDC_TXT_SOURCE,  L.lblSourceMonitor);
    SetDlgItemTextW(hwnd, IDC_BTN_REFRESH, L.btnRefresh);
    SetDlgItemTextW(hwnd, IDC_TXT_TARGET,  L.lblDisplayOn);
    SetDlgItemTextW(hwnd, IDC_TXT_HOTKEY,  L.lblHotkey);
    SetDlgItemTextW(hwnd, IDC_BTN_DEF_HK,  L.btnDefault);
    SetDlgItemTextW(hwnd, IDC_TXT_WIDTH,   L.lblWidth);
    SetDlgItemTextW(hwnd, IDC_TXT_OPACITY, L.lblOpacity);
    SetDlgItemTextW(hwnd, IDC_TXT_MARGIN,  L.lblMargin);
    SetDlgItemTextW(hwnd, IDC_TXT_FPS,     L.lblFps);

    // Tab 1 (Settings)
    SetDlgItemTextW(hwnd, IDC_TXT_LANG,      L.lblLanguage);
    SetDlgItemTextW(hwnd, IDC_CHK_TOPMOST,   L.chkTopmost);
    SetDlgItemTextW(hwnd, IDC_CHK_CLICKTHRU, L.chkClickThrough);
    SetDlgItemTextW(hwnd, IDC_CHK_CURSOR,    L.chkShowCursor);
    SetDlgItemTextW(hwnd, IDC_CHK_EXCLUDE,   L.chkExcludeCap);
    SetDlgItemTextW(hwnd, IDC_CHK_AUTOSTART, L.chkAutostart);

    // Footer
    SetDlgItemTextW(hwnd, IDC_BTN_SAVE,  L.btnSave);
    SetDlgItemTextW(hwnd, IDC_BTN_CLOSE, L.btnClose);

    // Repopulate monitor combos with localized labels
    PopulateMonitorCombos(hwnd, g.cfg.sourceDevice, g.cfg.displayMode, g.cfg.displayDevice);

    // Update language dropdown selection
    SendDlgItemMessageW(hwnd, IDC_CB_LANG, CB_SETCURSEL, (WPARAM)FindLanguageIndex(g.cfg.language), 0);

    if (!g.capturingHotkey) {
        SetDlgItemTextW(hwnd, IDC_EDIT_HOTKEY, FormatHotkey(g.pendingHkMods, g.pendingHkVk, L.hkUnset).c_str());
    }

    UpdateSettingsStatusLabel();
    g.syncingUi = prevSync;
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

static void SyncSettingsUiFromConfig() {
    if (!g.hwndSettings || !IsWindow(g.hwndSettings)) return;
    HWND hwnd = g.hwndSettings;
    const LangPack& L = Tr();
    bool prevSync = g.syncingUi;
    g.syncingUi = true;

    int srcIdx = FindMonitorIndexByDevice(g.settingsMonitors, g.cfg.sourceDevice);
    if (srcIdx >= 0) {
        SendDlgItemMessageW(hwnd, IDC_CB_SOURCE, CB_SETCURSEL, (WPARAM)srcIdx, 0);
    }

    int dstSel = 0;
    if (g.cfg.displayMode == (int)TargetDisplayMode::Cursor) {
        dstSel = 1;
    } else if (g.cfg.displayMode == (int)TargetDisplayMode::Specific) {
        int dIdx = FindMonitorIndexByDevice(g.settingsMonitors, g.cfg.displayDevice);
        if (dIdx >= 0) dstSel = dIdx + 2;
    }
    SendDlgItemMessageW(hwnd, IDC_CB_TARGET, CB_SETCURSEL, (WPARAM)dstSel, 0);

    SendDlgItemMessageW(hwnd, IDC_CB_LANG, CB_SETCURSEL, (WPARAM)FindLanguageIndex(g.cfg.language), 0);

    if (!g.capturingHotkey) {
        g.pendingHkMods = g.cfg.hotkeyMods;
        g.pendingHkVk   = g.cfg.hotkeyVk;
        SetDlgItemTextW(hwnd, IDC_EDIT_HOTKEY, FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset).c_str());
    }

    SendDlgItemMessageW(hwnd, IDC_SL_WIDTH, TBM_SETPOS, TRUE, g.cfg.pipWidth);
    wchar_t wbuf[32]; swprintf(wbuf, 32, L"%d px", g.cfg.pipWidth);
    SetDlgItemTextW(hwnd, IDC_LBL_WIDTH, wbuf);

    SendDlgItemMessageW(hwnd, IDC_SL_OPACITY, TBM_SETPOS, TRUE, g.cfg.opacityPct);
    wchar_t obuf[32]; swprintf(obuf, 32, L"%d %%", g.cfg.opacityPct);
    SetDlgItemTextW(hwnd, IDC_LBL_OPACITY, obuf);

    wchar_t mbuf[16]; swprintf(mbuf, 16, L"%d", g.cfg.margin);
    wchar_t curMbuf[32] = {};
    GetDlgItemTextW(hwnd, IDC_EDIT_MARGIN, curMbuf, 32);
    if (wcscmp(mbuf, curMbuf) != 0) {
        SetDlgItemTextW(hwnd, IDC_EDIT_MARGIN, mbuf);
    }

    int fpsSel = (g.cfg.fps == 15) ? 0 : (g.cfg.fps == 60 ? 2 : 1);
    SendDlgItemMessageW(hwnd, IDC_CB_FPS, CB_SETCURSEL, (WPARAM)fpsSel, 0);

    CheckDlgButton(hwnd, IDC_CHK_TOPMOST,   g.cfg.alwaysOnTop      ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd, IDC_CHK_CLICKTHRU, g.cfg.clickThrough     ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd, IDC_CHK_CURSOR,    g.cfg.showCursor       ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd, IDC_CHK_EXCLUDE,   g.cfg.excludeFromCap   ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd, IDC_CHK_AUTOSTART, g.cfg.startWithWindows ? BST_CHECKED : BST_UNCHECKED);

    UpdateSettingsStatusLabel();
    g.syncingUi = prevSync;
}

static LRESULT CALLBACK HotkeyEditSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SETFOCUS) {
        g.capturingHotkey = true;
        UnregisterHotKey(g.hwndHost, HOTKEY_ID_TOGGLE);
        SetWindowTextW(hwnd, Tr().hkPrompt);
        return 0;
    }
    if (msg == WM_KILLFOCUS) {
        g.capturingHotkey = false;
        std::wstring txt = FormatHotkey(g.pendingHkMods, g.pendingHkVk, Tr().hkUnset);
        SetWindowTextW(hwnd, txt.c_str());
        RegisterGlobalHotkey();
        UpdateSettingsStatusLabel();
        return 0;
    }
    if (msg == WM_GETDLGCODE) {
        return DLGC_WANTALLKEYS;
    }
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        UINT vk = (UINT)wp;
        // Ignore pure modifier presses until actual key is pressed
        if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL ||
            vk == VK_MENU    || vk == VK_LMENU    || vk == VK_RMENU    ||
            vk == VK_SHIFT   || vk == VK_LSHIFT   || vk == VK_RSHIFT   ||
            vk == VK_LWIN    || vk == VK_RWIN) {
            UINT mods = 0;
            if (GetKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
            if (GetKeyState(VK_MENU)    & 0x8000) mods |= MOD_ALT;
            if (GetKeyState(VK_SHIFT)   & 0x8000) mods |= MOD_SHIFT;
            if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
            std::wstring partial;
            if (mods & MOD_CONTROL) partial += L"Ctrl + ";
            if (mods & MOD_ALT)     partial += L"Alt + ";
            if (mods & MOD_SHIFT)   partial += L"Shift + ";
            if (mods & MOD_WIN)     partial += L"Win + ";
            partial += L"...";
            SetWindowTextW(hwnd, partial.c_str());
            return 0;
        }
        if (vk == VK_ESCAPE) {
            // Cancel editing
            SetFocus(GetDlgItem(g.hwndSettings, IDC_BTN_SAVE));
            return 0;
        }
        UINT mods = 0;
        if (GetKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
        if (GetKeyState(VK_MENU)    & 0x8000) mods |= MOD_ALT;
        if (GetKeyState(VK_SHIFT)   & 0x8000) mods |= MOD_SHIFT;
        if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;

        // Require at least one modifier unless it's a function key F1..F24 or PrintScreen/Pause
        bool isFn = (vk >= VK_F1 && vk <= VK_F24) || vk == VK_PAUSE || vk == VK_SNAPSHOT || vk == VK_SCROLL;
        if (mods == 0 && !isFn) {
            SetWindowTextW(hwnd, Tr().hkNeedMod);
            return 0;
        }

        g.pendingHkMods = mods;
        g.pendingHkVk   = vk;
        g.cfg.hotkeyMods = mods;
        g.cfg.hotkeyVk   = vk;
        SaveConfig(g.cfg);
        SetWindowTextW(hwnd, FormatHotkey(mods, vk).c_str());
        SetFocus(GetDlgItem(g.hwndSettings, IDC_BTN_SAVE));
        AddOrUpdateTrayIcon();
        return 0;
    }
    if (msg == WM_CHAR || msg == WM_SYSCHAR || msg == WM_SYSKEYUP || msg == WM_KEYUP) {
        return 0;
    }
    return CallWindowProcW(g.origHkEditProc, hwnd, msg, wp, lp);
}

static void ReadSettingsFromUi(HWND hwnd) {
    // Language
    int langIdx = (int)SendDlgItemMessageW(hwnd, IDC_CB_LANG, CB_GETCURSEL, 0, 0);
    if (langIdx >= 0 && langIdx < GetLanguageCount()) {
        g.cfg.language = GetLanguageByIndex(langIdx).code;
    }

    // Source monitor
    int srcIdx = (int)SendDlgItemMessageW(hwnd, IDC_CB_SOURCE, CB_GETCURSEL, 0, 0);
    if (srcIdx >= 0 && srcIdx < (int)g.settingsMonitors.size()) {
        g.cfg.sourceDevice = g.settingsMonitors[srcIdx].deviceName;
    }

    // Target display monitor
    int dstIdx = (int)SendDlgItemMessageW(hwnd, IDC_CB_TARGET, CB_GETCURSEL, 0, 0);
    if (dstIdx == 0) {
        g.cfg.displayMode = (int)TargetDisplayMode::Primary;
        g.cfg.displayDevice.clear();
    } else if (dstIdx == 1) {
        g.cfg.displayMode = (int)TargetDisplayMode::Cursor;
        g.cfg.displayDevice.clear();
    } else if (dstIdx >= 2 && (dstIdx - 2) < (int)g.settingsMonitors.size()) {
        g.cfg.displayMode = (int)TargetDisplayMode::Specific;
        g.cfg.displayDevice = g.settingsMonitors[dstIdx - 2].deviceName;
    }

    // Hotkey
    if (g.pendingHkVk != 0) {
        g.cfg.hotkeyMods = g.pendingHkMods;
        g.cfg.hotkeyVk   = g.pendingHkVk;
    }

    // Sliders & numeric
    g.cfg.pipWidth   = (int)SendDlgItemMessageW(hwnd, IDC_SL_WIDTH, TBM_GETPOS, 0, 0);
    g.cfg.opacityPct = (int)SendDlgItemMessageW(hwnd, IDC_SL_OPACITY, TBM_GETPOS, 0, 0);

    wchar_t mbuf[32] = {};
    GetDlgItemTextW(hwnd, IDC_EDIT_MARGIN, mbuf, 32);
    g.cfg.margin = _wtoi(mbuf);

    int fpsIdx = (int)SendDlgItemMessageW(hwnd, IDC_CB_FPS, CB_GETCURSEL, 0, 0);
    if (fpsIdx == 0)      g.cfg.fps = 15;
    else if (fpsIdx == 1) g.cfg.fps = 30;
    else if (fpsIdx == 2) g.cfg.fps = 60;

    g.cfg.alwaysOnTop      = (IsDlgButtonChecked(hwnd, IDC_CHK_TOPMOST)   == BST_CHECKED);
    g.cfg.clickThrough     = (IsDlgButtonChecked(hwnd, IDC_CHK_CLICKTHRU) == BST_CHECKED);
    g.cfg.showCursor       = (IsDlgButtonChecked(hwnd, IDC_CHK_CURSOR)    == BST_CHECKED);
    g.cfg.excludeFromCap   = (IsDlgButtonChecked(hwnd, IDC_CHK_EXCLUDE)   == BST_CHECKED);
    g.cfg.startWithWindows = (IsDlgButtonChecked(hwnd, IDC_CHK_AUTOSTART) == BST_CHECKED);

    ClampConfig(g.cfg);
}

static LRESULT CALLBACK SettingsWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            // Prevent EN_CHANGE / CBN_SELCHANGE notifications fired during child creation
            // from running ReadSettingsFromUi() before all controls exist.
            g.syncingUi = true;
            const LangPack& L = Tr();
            UINT dpi = GetWindowDpiSafe(hwnd);
            auto S = [dpi](int v) { return DpiScale(v, dpi); };

            g.tab0Ctrls.clear();
            g.tab1Ctrls.clear();
            g.activeSettingsTab = 0;

            if (g.uiFont) DeleteObject(g.uiFont);
            if (g.uiFontBold) DeleteObject(g.uiFontBold);
            g.uiFont = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g.uiFontBold = CreateFontW(-S(13), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            auto AddCtrl = [&](const wchar_t* cls, const wchar_t* text, DWORD style,
                               int x, int y, int w, int h, int id, DWORD exStyle = 0,
                               std::vector<HWND>* tabBucket = nullptr) -> HWND {
                HWND c = CreateWindowExW(exStyle, cls, text,
                                         WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style,
                                         S(x), S(y), S(w), S(h), hwnd,
                                         (HMENU)(INT_PTR)id, g.hInst, nullptr);
                SendMessageW(c, WM_SETFONT, (WPARAM)g.uiFont, TRUE);
                if (tabBucket) tabBucket->push_back(c);
                return c;
            };

            // Native Tab control
            HWND hTab = CreateWindowExW(0, WC_TABCONTROLW, L"",
                                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_TABS,
                                        S(12), S(12), S(544), S(286),
                                        hwnd, (HMENU)(INT_PTR)IDC_TAB_MAIN, g.hInst, nullptr);
            SendMessageW(hTab, WM_SETFONT, (WPARAM)g.uiFont, TRUE);

            TCITEMW tie{};
            tie.mask = TCIF_TEXT;
            tie.pszText = const_cast<wchar_t*>(L.tabPreview);
            TabCtrl_InsertItem(hTab, 0, &tie);
            tie.pszText = const_cast<wchar_t*>(L.tabSettings);
            TabCtrl_InsertItem(hTab, 1, &tie);

            // ---- Tab 0: Preview ----
            int y = 52;
            AddCtrl(L"STATIC", L.lblSourceMonitor, 0, 28, y + 3, 150, 20, IDC_TXT_SOURCE, 0, &g.tab0Ctrls);
            AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 184, y, 272, 200, IDC_CB_SOURCE, 0, &g.tab0Ctrls);
            AddCtrl(L"BUTTON", L.btnRefresh, BS_PUSHBUTTON | WS_TABSTOP, 464, y - 1, 76, 25, IDC_BTN_REFRESH, 0, &g.tab0Ctrls);
            y += 34;

            AddCtrl(L"STATIC", L.lblDisplayOn, 0, 28, y + 3, 150, 20, IDC_TXT_TARGET, 0, &g.tab0Ctrls);
            AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 184, y, 356, 200, IDC_CB_TARGET, 0, &g.tab0Ctrls);
            y += 34;

            AddCtrl(L"STATIC", L.lblHotkey, 0, 28, y + 3, 150, 20, IDC_TXT_HOTKEY, 0, &g.tab0Ctrls);
            HWND hkEdit = AddCtrl(L"EDIT", L"", ES_CENTER | ES_READONLY | WS_TABSTOP,
                                  184, y, 272, 24, IDC_EDIT_HOTKEY, WS_EX_CLIENTEDGE, &g.tab0Ctrls);
            AddCtrl(L"BUTTON", L.btnDefault, BS_PUSHBUTTON | WS_TABSTOP, 464, y - 1, 76, 25, IDC_BTN_DEF_HK, 0, &g.tab0Ctrls);
            g.origHkEditProc = (WNDPROC)SetWindowLongPtrW(hkEdit, GWLP_WNDPROC, (LONG_PTR)HotkeyEditSubclassProc);
            y += 38;

            AddCtrl(L"STATIC", L"", SS_ETCHEDHORZ, 28, y, 512, 2, IDC_SEP_PREVIEW, 0, &g.tab0Ctrls);
            y += 14;

            AddCtrl(L"STATIC", L.lblWidth, 0, 28, y + 4, 150, 20, IDC_TXT_WIDTH, 0, &g.tab0Ctrls);
            HWND slW = AddCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS | WS_TABSTOP, 180, y, 290, 28, IDC_SL_WIDTH, 0, &g.tab0Ctrls);
            SendMessageW(slW, TBM_SETRANGE, TRUE, MAKELPARAM(160, 1280));
            SendMessageW(slW, TBM_SETTICFREQ, 112, 0);
            SendMessageW(slW, TBM_SETPOS, TRUE, g.cfg.pipWidth);
            wchar_t wbuf[32]; swprintf(wbuf, 32, L"%d px", g.cfg.pipWidth);
            AddCtrl(L"STATIC", wbuf, SS_RIGHT, 476, y + 4, 64, 20, IDC_LBL_WIDTH, 0, &g.tab0Ctrls);
            y += 36;

            AddCtrl(L"STATIC", L.lblOpacity, 0, 28, y + 4, 150, 20, IDC_TXT_OPACITY, 0, &g.tab0Ctrls);
            HWND slO = AddCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS | WS_TABSTOP, 180, y, 290, 28, IDC_SL_OPACITY, 0, &g.tab0Ctrls);
            SendMessageW(slO, TBM_SETRANGE, TRUE, MAKELPARAM(25, 100));
            SendMessageW(slO, TBM_SETTICFREQ, 15, 0);
            SendMessageW(slO, TBM_SETPOS, TRUE, g.cfg.opacityPct);
            wchar_t obuf[32]; swprintf(obuf, 32, L"%d %%", g.cfg.opacityPct);
            AddCtrl(L"STATIC", obuf, SS_RIGHT, 476, y + 4, 64, 20, IDC_LBL_OPACITY, 0, &g.tab0Ctrls);
            y += 38;

            AddCtrl(L"STATIC", L.lblMargin, 0, 28, y + 3, 150, 20, IDC_TXT_MARGIN, 0, &g.tab0Ctrls);
            wchar_t mbuf[16]; swprintf(mbuf, 16, L"%d", g.cfg.margin);
            AddCtrl(L"EDIT", mbuf, ES_NUMBER | ES_CENTER | WS_TABSTOP, 184, y, 64, 23, IDC_EDIT_MARGIN, WS_EX_CLIENTEDGE, &g.tab0Ctrls);

            AddCtrl(L"STATIC", L.lblFps, SS_RIGHT, 342, y + 3, 92, 20, IDC_TXT_FPS, 0, &g.tab0Ctrls);
            HWND cbFps = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 442, y, 98, 120, IDC_CB_FPS, 0, &g.tab0Ctrls);
            SendMessageW(cbFps, CB_ADDSTRING, 0, (LPARAM)L"15 FPS");
            SendMessageW(cbFps, CB_ADDSTRING, 0, (LPARAM)L"30 FPS");
            SendMessageW(cbFps, CB_ADDSTRING, 0, (LPARAM)L"60 FPS");
            SendMessageW(cbFps, CB_SETCURSEL, g.cfg.fps == 15 ? 0 : (g.cfg.fps == 60 ? 2 : 1), 0);

            // ---- Tab 1: Settings ----
            int sy = 56;
            AddCtrl(L"STATIC", L.lblLanguage, 0, 28, sy + 3, 150, 20, IDC_TXT_LANG, 0, &g.tab1Ctrls);
            HWND cbLang = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                                  184, sy, 356, 260, IDC_CB_LANG, 0, &g.tab1Ctrls);
            for (int i = 0; i < GetLanguageCount(); ++i) {
                SendMessageW(cbLang, CB_ADDSTRING, 0, (LPARAM)GetLanguageByIndex(i).nativeName);
            }
            SendMessageW(cbLang, CB_SETCURSEL, (WPARAM)FindLanguageIndex(g.cfg.language), 0);
            sy += 38;

            AddCtrl(L"STATIC", L"", SS_ETCHEDHORZ, 28, sy, 512, 2, IDC_SEP_SETTINGS, 0, &g.tab1Ctrls);
            sy += 16;

            auto AddChk = [&](const wchar_t* text, int id, bool checked) {
                HWND c = AddCtrl(L"BUTTON", text, BS_AUTOCHECKBOX | WS_TABSTOP,
                                 28, sy, 512, 24, id, 0, &g.tab1Ctrls);
                CheckDlgButton(hwnd, id, checked ? BST_CHECKED : BST_UNCHECKED);
                sy += 30;
                return c;
            };
            AddChk(L.chkTopmost,      IDC_CHK_TOPMOST,   g.cfg.alwaysOnTop);
            AddChk(L.chkClickThrough, IDC_CHK_CLICKTHRU, g.cfg.clickThrough);
            AddChk(L.chkShowCursor,   IDC_CHK_CURSOR,    g.cfg.showCursor);
            AddChk(L.chkExcludeCap,   IDC_CHK_EXCLUDE,   g.cfg.excludeFromCap);
            AddChk(L.chkAutostart,    IDC_CHK_AUTOSTART, g.cfg.startWithWindows);

            // ---- Shared footer ----
            int fy = 310;
            HWND st = AddCtrl(L"STATIC", L"", 0, 14, fy, 540, 34, IDC_LBL_STATUS);
            SendMessageW(st, WM_SETFONT, (WPARAM)g.uiFont, TRUE);
            fy += 40;

            HWND btnPrev = AddCtrl(L"BUTTON", L.btnShowPreview, BS_PUSHBUTTON | WS_TABSTOP, 14, fy, 150, 30, IDC_BTN_PREVIEW);
            SendMessageW(btnPrev, WM_SETFONT, (WPARAM)g.uiFont, TRUE);
            HWND btnSave = AddCtrl(L"BUTTON", L.btnSave, BS_DEFPUSHBUTTON | WS_TABSTOP, 364, fy, 92, 30, IDC_BTN_SAVE);
            SendMessageW(btnSave, WM_SETFONT, (WPARAM)g.uiFontBold, TRUE);
            AddCtrl(L"BUTTON", L.btnClose, BS_PUSHBUTTON | WS_TABSTOP, 464, fy, 92, 30, IDC_BTN_CLOSE);

            // Init dynamic values
            g.pendingHkMods = g.cfg.hotkeyMods;
            g.pendingHkVk   = g.cfg.hotkeyVk;
            SetWindowTextW(hkEdit, FormatHotkey(g.pendingHkMods, g.pendingHkVk, L.hkUnset).c_str());
            PopulateMonitorCombos(hwnd, g.cfg.sourceDevice, g.cfg.displayMode, g.cfg.displayDevice);

            // Ensure tab control stays strictly behind all page and footer controls
            SetWindowPos(hTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            SwitchSettingsTab(hwnd, 0);

            // Resize client area cleanly to exact scaled height and center on cursor monitor
            RECT rc = { 0, 0, S(568), S(fy + 46) };
            AdjustWindowRectEx(&rc, GetWindowLongW(hwnd, GWL_STYLE), FALSE, GetWindowLongW(hwnd, GWL_EXSTYLE));
            int ww = rc.right - rc.left;
            int hh = rc.bottom - rc.top;
            RECT wa{};
            POINT curPt{};
            GetCursorPos(&curPt);
            HMONITOR hMon = MonitorFromPoint(curPt, MONITOR_DEFAULTTOPRIMARY);
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            if (GetMonitorInfoW(hMon, &mi)) {
                wa = mi.rcWork;
            } else {
                SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
            }
            int cx = wa.left + ((wa.right - wa.left) - ww) / 2;
            int cy = wa.top + ((wa.bottom - wa.top) - hh) / 2;
            SetWindowPos(hwnd, nullptr, cx, cy, ww, hh, SWP_NOZORDER);

            g.hwndSettings = hwnd;
            UpdateSettingsStatusLabel();
            SetTimer(hwnd, TIMER_STATUS_ID, 750, nullptr);
            g.syncingUi = false;
            return 0;
        }

        case WM_NOTIFY: {
            auto* nm = reinterpret_cast<NMHDR*>(lp);
            if (nm && nm->idFrom == IDC_TAB_MAIN && nm->code == TCN_SELCHANGE) {
                int sel = TabCtrl_GetCurSel(nm->hwndFrom);
                SwitchSettingsTab(hwnd, sel);
                return 0;
            }
            break;
        }

        case WM_HSCROLL: {
            if (g.syncingUi) return 0;
            HWND src = (HWND)lp;
            int code = LOWORD(wp);
            if (src == GetDlgItem(hwnd, IDC_SL_WIDTH)) {
                int v = (int)SendMessageW(src, TBM_GETPOS, 0, 0);
                wchar_t b[32]; swprintf(b, 32, L"%d px", v);
                SetDlgItemTextW(hwnd, IDC_LBL_WIDTH, b);
                g.cfg.pipWidth = v;
                ApplyConfigLive(false);
                if (code == TB_ENDTRACK || code == SB_ENDSCROLL || code == TB_THUMBPOSITION) {
                    SaveConfig(g.cfg);
                }
            } else if (src == GetDlgItem(hwnd, IDC_SL_OPACITY)) {
                int v = (int)SendMessageW(src, TBM_GETPOS, 0, 0);
                wchar_t b[32]; swprintf(b, 32, L"%d %%", v);
                SetDlgItemTextW(hwnd, IDC_LBL_OPACITY, b);
                g.cfg.opacityPct = v;
                ApplyConfigLive(false);
                if (code == TB_ENDTRACK || code == SB_ENDSCROLL || code == TB_THUMBPOSITION) {
                    SaveConfig(g.cfg);
                }
            }
            return 0;
        }

        case WM_COMMAND: {
            if (g.syncingUi) return 0;
            int id = LOWORD(wp);
            int code = HIWORD(wp);

            if (id == IDC_BTN_REFRESH && code == BN_CLICKED) {
                std::wstring curSrc = g.cfg.sourceDevice;
                int sIdx = (int)SendDlgItemMessageW(hwnd, IDC_CB_SOURCE, CB_GETCURSEL, 0, 0);
                if (sIdx >= 0 && sIdx < (int)g.settingsMonitors.size()) {
                    curSrc = g.settingsMonitors[sIdx].deviceName;
                }
                g.syncingUi = true;
                PopulateMonitorCombos(hwnd, curSrc, g.cfg.displayMode, g.cfg.displayDevice);
                g.syncingUi = false;
                return 0;
            }
            if (id == IDC_CB_LANG && code == CBN_SELCHANGE) {
                int sel = (int)SendDlgItemMessageW(hwnd, IDC_CB_LANG, CB_GETCURSEL, 0, 0);
                if (sel >= 0 && sel < GetLanguageCount()) {
                    g.cfg.language = GetLanguageByIndex(sel).code;
                    SaveConfig(g.cfg);
                    ApplyLanguageToSettingsUi(hwnd);
                    AddOrUpdateTrayIcon();
                }
                return 0;
            }
            if (id == IDC_BTN_DEF_HK && code == BN_CLICKED) {
                g.pendingHkMods = MOD_CONTROL | MOD_ALT;
                g.pendingHkVk   = 'M';
                g.cfg.hotkeyMods = g.pendingHkMods;
                g.cfg.hotkeyVk   = g.pendingHkVk;
                SetDlgItemTextW(hwnd, IDC_EDIT_HOTKEY, FormatHotkey(g.pendingHkMods, g.pendingHkVk, Tr().hkUnset).c_str());
                SaveConfig(g.cfg);
                RegisterGlobalHotkey();
                AddOrUpdateTrayIcon();
                UpdateSettingsStatusLabel();
                return 0;
            }
            if ((id == IDC_CHK_TOPMOST || id == IDC_CHK_CLICKTHRU || id == IDC_CHK_CURSOR ||
                 id == IDC_CHK_EXCLUDE || id == IDC_CHK_AUTOSTART) && code == BN_CLICKED) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                ApplyConfigLive(false);
                return 0;
            }
            if (id == IDC_CB_SOURCE && code == CBN_SELCHANGE) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                ApplyConfigLive(true);
                return 0;
            }
            if (id == IDC_CB_TARGET && code == CBN_SELCHANGE) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                g.manualMoved = false;
                ApplyConfigLive(false);
                return 0;
            }
            if (id == IDC_CB_FPS && code == CBN_SELCHANGE) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                ApplyConfigLive(false);
                return 0;
            }
            if (id == IDC_EDIT_MARGIN && code == EN_CHANGE) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                g.manualMoved = false;
                ApplyConfigLive(false);
                return 0;
            }
            if (id == IDC_BTN_PREVIEW && code == BN_CLICKED) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                if (g.pipVisible) {
                    HidePip();
                } else {
                    ApplyConfigLive(false);
                    ShowPip();
                }
                return 0;
            }
            if (id == IDC_BTN_SAVE && code == BN_CLICKED) {
                ReadSettingsFromUi(hwnd);
                SaveConfig(g.cfg);
                g.manualMoved = false;
                ApplyConfigLive(false);
                if (!g.hotkeyOk) {
                    MessageBoxW(hwnd, Tr().msgHotkeyBusy, Tr().appName, MB_ICONWARNING | MB_OK);
                }
                return 0;
            }
            if (id == IDC_BTN_CLOSE || id == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }

        case WM_TIMER:
            if (wp == TIMER_STATUS_ID) UpdateSettingsStatusLabel();
            return 0;

        case WM_CTLCOLORSTATIC: {
            HWND ctrl = (HWND)lp;
            if (IsTabPageCtrl(ctrl)) {
                SetTextColor((HDC)wp, GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
                SetBkMode((HDC)wp, TRANSPARENT);
                return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
            }
            if (ctrl == GetDlgItem(hwnd, IDC_LBL_STATUS) && !g.hotkeyOk) {
                SetTextColor((HDC)wp, RGB(180, 40, 30));
            } else {
                SetTextColor((HDC)wp, GetSysColor(COLOR_WINDOWTEXT));
            }
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        }

        case WM_CTLCOLORBTN: {
            HWND ctrl = (HWND)lp;
            if (IsTabPageCtrl(ctrl)) {
                SetTextColor((HDC)wp, GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
                SetBkMode((HDC)wp, TRANSPARENT);
                return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
            }
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        }

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_STATUS_ID);
            g.tab0Ctrls.clear();
            g.tab1Ctrls.clear();
            g.activeSettingsTab = 0;
            g.capturingHotkey = false;
            g.hwndSettings = nullptr;
            RegisterGlobalHotkey();
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void OpenSettingsWindow() {
    if (g.hwndSettings && IsWindow(g.hwndSettings)) {
        ShowWindow(g.hwndSettings, SW_SHOWNORMAL);
        SetForegroundWindow(g.hwndSettings);
        return;
    }
    HWND hwnd = CreateWindowExW(
        0, kSettingsClass, Tr().settingsTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 588, 460,
        nullptr, nullptr, g.hInst, nullptr);
    if (hwnd) {
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)g.hIcon);
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g.hIconSmall);
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        SetForegroundWindow(hwnd);
    }
}

// ============================================================================
// PiP Overlay Window
// ============================================================================

static LRESULT CALLBACK PipWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_NCHITTEST: {
            if (g.cfg.clickThrough) return HTTRANSPARENT;
            return HTCLIENT;
        }
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            if (g.pipVisible) {
                g.capture.RequestRedraw();
            }
            return 0;
        }

        case WM_SIZE: {
            int w = LOWORD(lp);
            int h = HIWORD(lp);
            if (g.pipVisible && w > 0 && h > 0) {
                g.capture.NotifyResize(w, h);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            if (!g.cfg.clickThrough) {
                g.dragging = true;
                g.dragMoved = false;
                SetCapture(hwnd);
                GetCursorPos(&g.dragStartCursor);
                RECT rc{};
                GetWindowRect(hwnd, &rc);
                g.dragStartWin.x = rc.left;
                g.dragStartWin.y = rc.top;
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (g.dragging) {
                POINT pt{};
                GetCursorPos(&pt);
                int dx = pt.x - g.dragStartCursor.x;
                int dy = pt.y - g.dragStartCursor.y;
                if (!g.dragMoved && (abs(dx) >= 4 || abs(dy) >= 4)) {
                    g.dragMoved = true;
                }
                if (g.dragMoved) {
                    SetWindowPos(hwnd, nullptr, g.dragStartWin.x + dx, g.dragStartWin.y + dy,
                                 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                    g.manualMoved = true;
                }
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (g.dragging) {
                g.dragging = false;
                g.dragMoved = false;
                ReleaseCapture();
            }
            return 0;
        }

        case WM_CAPTURECHANGED: {
            g.dragging = false;
            g.dragMoved = false;
            return 0;
        }

        case WM_LBUTTONDBLCLK: {
            HidePip();
            return 0;
        }

        case WM_RBUTTONUP: {
            ShowContextMenu(g.hwndHost);
            return 0;
        }

        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wp);
            int step = (delta > 0) ? 40 : -40;
            int newW = g.cfg.pipWidth + step;
            if (newW < 160) newW = 160;
            if (newW > 1280) newW = 1280;
            if (newW != g.cfg.pipWidth) {
                g.cfg.pipWidth = newW;
                SaveConfig(g.cfg);
                PositionPipBottomRight(g.manualMoved);
                SyncSettingsUiFromConfig();
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ============================================================================
// Hidden Host Window (tray icon, global hotkey, display change events)
// ============================================================================

static LRESULT CALLBACK HostWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g.msgTaskbarCreated && g.msgTaskbarCreated != 0) {
        AddOrUpdateTrayIcon(true);
        return 0;
    }
    if (msg == g.msgOpenSettings && g.msgOpenSettings != 0) {
        OpenSettingsWindow();
        return 0;
    }

    switch (msg) {
        case WM_HOTKEY:
            if (wp == HOTKEY_ID_TOGGLE) {
                TogglePip();
            }
            return 0;

        case WM_TRAYICON:
            if (lp == WM_LBUTTONUP) {
                if (g.ignoreNextTrayLBtnUp) {
                    g.ignoreNextTrayLBtnUp = false;
                    return 0;
                }
                TogglePip();
            } else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
                ShowContextMenu(hwnd);
            } else if (lp == WM_LBUTTONDBLCLK) {
                g.ignoreNextTrayLBtnUp = true;
                OpenSettingsWindow();
            }
            return 0;

        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            RefreshMonitors();
            if (g.pipVisible) {
                PositionPipBottomRight(false);
                MonitorInfoEx src = ResolveSourceMonitor(g.monitors, g.cfg.sourceDevice);
                CaptureParams cp;
                cp.sourceDevice = src.deviceName;
                cp.sourceMonitor = src.handle;
                cp.sourceBounds = src.bounds;
                cp.fps = g.cfg.fps;
                cp.showCursor = g.cfg.showCursor;
                g.capture.UpdateParams(cp, true);
            }
            return 0;

        case WM_DESTROY:
            HidePip();
            UnregisterHotKey(hwnd, HOTKEY_ID_TOGGLE);
            RemoveTrayIcon();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ============================================================================
// Entry Point
// ============================================================================

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR lpCmdLine, int) {
    g.hInst = hInst;
    g.msgOpenSettings   = RegisterWindowMessageW(L"MonitorPiP_OpenSettings_Msg");
    g.msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    // Single instance guard
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        PostMessageW(HWND_BROADCAST, g.msgOpenSettings, 0, 0);
        CloseHandle(hMutex);
        return 0;
    }

    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_TAB_CLASSES };
    InitCommonControlsEx(&icc);

    g.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    g.hIconSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                     GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);

    // Load configuration
    g.cfg = LoadConfig();
    RefreshMonitors();

    // Register window classes
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = g.hIcon;
    wc.hIconSm = g.hIconSmall;

    wc.lpfnWndProc = HostWndProc;
    wc.lpszClassName = kHostClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = PipWndProc;
    wc.style = CS_DBLCLKS;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = kPipClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = SettingsWndProc;
    wc.style = 0;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kSettingsClass;
    RegisterClassExW(&wc);

    // Hidden host window
    g.hwndHost = CreateWindowExW(0, kHostClass, L"peekTrigger", WS_OVERLAPPED,
                                 0, 0, 0, 0, nullptr, nullptr, hInst, nullptr);
    if (!g.hwndHost) return 1;

    // Borderless PiP overlay window (starts hidden)
    g.hwndPip = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        kPipClass, L"peekTrigger Live",
        WS_POPUP,
        0, 0, g.cfg.pipWidth, MulDiv(g.cfg.pipWidth, 9, 16),
        nullptr, nullptr, hInst, nullptr);
    if (!g.hwndPip) return 1;

    ApplyWindowStylesAndDwm();
    RegisterGlobalHotkey();
    AddOrUpdateTrayIcon(true);

    bool selfTestArg     = (lpCmdLine && wcsstr(lpCmdLine, L"--selftest") != nullptr);
    bool dumpUiArg       = (lpCmdLine && wcsstr(lpCmdLine, L"--dump-ui") != nullptr);
    bool openSettingsArg = (lpCmdLine && wcsstr(lpCmdLine, L"--settings") != nullptr);
    bool showNowArg      = (lpCmdLine && wcsstr(lpCmdLine, L"--show") != nullptr);

    if (selfTestArg) {
        auto PumpMsgs = [](DWORD ms) {
            ULONGLONG end = GetTickCount64() + ms;
            MSG m{};
            while (GetTickCount64() < end) {
                while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&m);
                    DispatchMessageW(&m);
                }
                Sleep(10);
            }
        };

        AppConfig origCfg = g.cfg;
        g.cfg.clickThrough = false;
        g.cfg.alwaysOnTop = true;
        g.cfg.opacityPct = 100;

        ShowPip();
        PumpMsgs(600);
        CaptureBackend bk = g.capture.GetBackend();
        int sw = 0, sh = 0;
        g.capture.GetSourceSize(sw, sh);
        RECT prc{};
        GetWindowRect(g.hwndPip, &prc);
        POINT center{ (prc.left + prc.right) / 2, (prc.top + prc.bottom) / 2 };

        // Register a tiny opaque test class (unlike STATIC, DefWindowProcW returns HTCLIENT)
        WNDCLASSEXW bgWc{};
        bgWc.cbSize = sizeof(bgWc);
        bgWc.hInstance = hInst;
        bgWc.lpfnWndProc = DefWindowProcW;
        bgWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        bgWc.lpszClassName = L"MonitorPiP_BgTestWnd";
        RegisterClassExW(&bgWc);

        // Create topmost background target window directly behind g.hwndPip
        HWND hwndBg = CreateWindowExW(
            WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
            L"MonitorPiP_BgTestWnd", L"BgTest",
            WS_POPUP | WS_VISIBLE,
            prc.left, prc.top, prc.right - prc.left, prc.bottom - prc.top,
            nullptr, nullptr, hInst, nullptr);
        SetWindowPos(hwndBg, HWND_TOPMOST, prc.left, prc.top,
                     prc.right - prc.left, prc.bottom - prc.top,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        SetWindowPos(g.hwndPip, HWND_TOPMOST, prc.left, prc.top,
                     prc.right - prc.left, prc.bottom - prc.top,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        PumpMsgs(120);

        // Test 1: capture backend running click-through OFF -> hits g.hwndPip
        HWND hitOff = WindowFromPoint(center);
        LONG_PTR exOff = GetWindowLongPtrW(g.hwndPip, GWL_EXSTYLE);
        bool passOff = (hitOff == g.hwndPip) && ((exOff & WS_EX_TRANSPARENT) == 0);

        // Test 2: toggle click-through ON live while visible & capturing -> hits hwndBg
        g.cfg.clickThrough = true;
        ApplyWindowStylesAndDwm();
        PumpMsgs(250);
        HWND hitOn = WindowFromPoint(center);
        LONG_PTR exOn = GetWindowLongPtrW(g.hwndPip, GWL_EXSTYLE);
        bool passOn = (hitOn == hwndBg) && ((exOn & WS_EX_TRANSPARENT) != 0);

        // Test 3: opacity LWA_ALPHA check
        g.cfg.opacityPct = 60;
        ApplyWindowStylesAndDwm();
        PumpMsgs(100);
        BYTE gotAlpha = 0;
        DWORD gotFlags = 0;
        bool passAlpha = (GetLayeredWindowAttributes(g.hwndPip, nullptr, &gotAlpha, &gotFlags) != FALSE) &&
                         ((gotFlags & LWA_ALPHA) != 0) && (gotAlpha == 153);

        HidePip();

        // Test 4: D3D11 DXGI_SWAP_EFFECT_DISCARD swapchain bound directly to g.hwndPip
        bool d3dCreated = false;
        bool passD3dOff = false;
        bool passD3dOn = false;
        HWND hitD3dOff = nullptr;
        HWND hitD3dOn = nullptr;
        HRESULT d3dHr = S_OK;
        {
            g.cfg.clickThrough = false;
            g.cfg.opacityPct = 100;
            ApplyWindowStylesAndDwm();
            ShowWindow(g.hwndPip, SW_SHOWNOACTIVATE);
            SetWindowPos(hwndBg, HWND_TOPMOST, prc.left, prc.top,
                         prc.right - prc.left, prc.bottom - prc.top,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
            SetWindowPos(g.hwndPip, HWND_TOPMOST, prc.left, prc.top,
                         prc.right - prc.left, prc.bottom - prc.top,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
            PumpMsgs(80);

            DXGI_SWAP_CHAIN_DESC sd{};
            sd.BufferCount       = 1;
            sd.BufferDesc.Width  = (UINT)(prc.right - prc.left);
            sd.BufferDesc.Height = (UINT)(prc.bottom - prc.top);
            sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            sd.OutputWindow      = g.hwndPip;
            sd.SampleDesc        = { 1, 0 };
            sd.Windowed          = TRUE;
            sd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;

            ComPtr<ID3D11Device> dev;
            ComPtr<ID3D11DeviceContext> ctx;
            ComPtr<IDXGISwapChain> sc;
            D3D_FEATURE_LEVEL gotFl{};
            d3dHr = D3D11CreateDeviceAndSwapChain(
                nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &gotFl, &ctx);
            if (SUCCEEDED(d3dHr) && sc && dev && ctx) {
                d3dCreated = true;
                ComPtr<ID3D11Texture2D> back;
                ComPtr<ID3D11RenderTargetView> rtv;
                bool hasRtv = SUCCEEDED(sc->GetBuffer(0, IID_PPV_ARGS(&back))) &&
                              SUCCEEDED(dev->CreateRenderTargetView(back.Get(), nullptr, &rtv));
                if (hasRtv) {
                    const float clr[4] = { 0.1f, 0.4f, 0.8f, 1.0f };
                    ctx->ClearRenderTargetView(rtv.Get(), clr);
                    sc->Present(0, 0);
                }
                PumpMsgs(120);
                hitD3dOff = WindowFromPoint(center);
                passD3dOff = (hitD3dOff == g.hwndPip);

                g.cfg.clickThrough = true;
                ApplyWindowStylesAndDwm();
                if (hasRtv) {
                    const float clr[4] = { 0.2f, 0.7f, 0.3f, 1.0f };
                    ctx->ClearRenderTargetView(rtv.Get(), clr);
                    sc->Present(0, 0);
                }
                PumpMsgs(150);
                hitD3dOn = WindowFromPoint(center);
                passD3dOn = (hitD3dOn == hwndBg);
            }
            ShowWindow(g.hwndPip, SW_HIDE);
        }

        if (hwndBg) DestroyWindow(hwndBg);

        // Test 5: i18n pack completeness & default English check
        bool passI18n = (GetLanguageCount() == 12) &&
                        (wcscmp(GetLanguageByIndex(0).code, L"en") == 0) &&
                        (wcscmp(GetLanguage(L"unknown_xx").code, L"en") == 0) &&
                        (wcscmp(GetLanguage(L"cs").code, L"cs") == 0);
        for (int li = 0; li < GetLanguageCount() && passI18n; ++li) {
            const LangPack& p = GetLanguageByIndex(li);
            if (!p.code || !p.nativeName || !p.appName || !p.settingsTitle ||
                !p.tabPreview || !p.tabSettings || !p.stateShown || !p.stateHidden ||
                !p.balloonReadyTitle || !p.balloonReadyFmt || !p.balloonHotkeyBusyFmt ||
                !p.menuShowFmt || !p.menuHideFmt || !p.menuSourceMonitor || !p.menuPreviewSize ||
                !p.menuWidthPxFmt || !p.menuClickThrough || !p.menuAlwaysOnTop || !p.menuResetPosition ||
                !p.menuSettings || !p.menuExit || !p.monPrimaryFmt || !p.monSecondaryPosFmt ||
                !p.monSecondaryFmt || !p.posLeft || !p.posRight || !p.posTop || !p.posBottom ||
                !p.lblSourceMonitor || !p.btnRefresh || !p.lblDisplayOn || !p.optPrimaryMon ||
                !p.optCursorMon || !p.optSpecificPrefix || !p.lblHotkey || !p.btnDefault ||
                !p.hkPrompt || !p.hkNeedMod || !p.hkUnset || !p.lblWidth || !p.lblOpacity ||
                !p.lblMargin || !p.lblFps || !p.lblLanguage || !p.chkTopmost || !p.chkClickThrough ||
                !p.chkShowCursor || !p.chkExcludeCap || !p.chkAutostart || !p.backendIdle ||
                !p.backendDxgi || !p.backendGdi || !p.backendError || !p.backendConnecting ||
                !p.statusActiveFmt || !p.statusBusyFmt || !p.btnShowPreview || !p.btnHidePreview ||
                !p.btnSave || !p.btnClose || !p.msgHotkeyBusy) {
                passI18n = false;
            }
        }
        std::wstring lblEn = g.monitors.empty() ? L"" : g.monitors[0].friendlyLabel(GetLanguage(L"en"));
        std::wstring lblCs = g.monitors.empty() ? L"" : g.monitors[0].friendlyLabel(GetLanguage(L"cs"));
        if (!g.monitors.empty() && (lblEn.find(L"Monitor 1") == std::wstring::npos ||
                                    lblCs.find(L"Monitor 1") == std::wstring::npos)) {
            passI18n = false;
        }

        // Test 6: Settings tabs, Z-order hit-testing, control state preservation & live language switching
        bool passTabs = false;
        bool tab0HitOk = false, tab1HitOk = false, settingsStateOk = false;
        g.cfg.fps = 30;
        g.cfg.alwaysOnTop = true;
        g.cfg.showCursor = true;
        g.cfg.excludeFromCap = true;
        g.cfg.clickThrough = false;
        g.cfg.language = L"en";
        OpenSettingsWindow();
        PumpMsgs(150);
        if (g.hwndSettings && IsWindow(g.hwndSettings)) {
            auto CenterInParent = [](HWND parent, HWND child) -> POINT {
                RECT cr{};
                GetWindowRect(child, &cr);
                POINT pt{ (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };
                ScreenToClient(parent, &pt);
                return pt;
            };
            auto SaveWindowBmp = [](HWND wnd, const wchar_t* filename) {
                RECT wr{};
                GetWindowRect(wnd, &wr);
                int w = wr.right - wr.left;
                int h = wr.bottom - wr.top;
                if (w <= 0 || h <= 0) return;
                HDC scr = GetDC(nullptr);
                HDC mem = CreateCompatibleDC(scr);
                BITMAPINFO bmi{};
                bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = w;
                bmi.bmiHeader.biHeight = h; // bottom-up 24-bit BMP
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 24;
                bmi.bmiHeader.biCompression = BI_RGB;
                void* bits = nullptr;
                HBITMAP dib = CreateDIBSection(scr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
                ReleaseDC(nullptr, scr);
                if (!dib || !mem) { if (dib) DeleteObject(dib); if (mem) DeleteDC(mem); return; }
                HGDIOBJ old = SelectObject(mem, dib);
                // PW_CLIENTONLY=0x1, PW_RENDERFULLCONTENT=0x2; try standard PrintWindow first, then WM_PRINT
                HBRUSH bg = GetSysColorBrush(COLOR_BTNFACE);
                RECT fillRc{ 0, 0, w, h };
                FillRect(mem, &fillRc, bg);
                if (!PrintWindow(wnd, mem, 0)) {
                    SendMessageW(wnd, WM_PRINT, (WPARAM)mem,
                                 PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN | PRF_OWNED);
                }
                // Check if output is still completely uniform (e.g. sandboxed PrintWindow); render client via WM_PRINT
                bool allZero = true;
                BYTE* pb = (BYTE*)bits;
                for (int k = 0; k < w * h * 3 && k < 20000; k += 17) {
                    if (pb[k] != 0) { allZero = false; break; }
                }
                if (allZero) {
                    FillRect(mem, &fillRc, bg);
                    SendMessageW(wnd, WM_PRINT, (WPARAM)mem,
                                 PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN);
                }
                int stride = ((w * 3) + 3) & ~3;
                DWORD imgSize = (DWORD)(stride * h);
                BITMAPFILEHEADER bfh{};
                bfh.bfType = 0x4D42;
                bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
                bfh.bfSize = bfh.bfOffBits + imgSize;
                std::wstring path = GetExePath();
                size_t sp = path.find_last_of(L"\\/");
                path = (sp != std::wstring::npos ? path.substr(0, sp + 1) : L"") + filename;
                FILE* bf = _wfopen(path.c_str(), L"wb");
                if (bf) {
                    fwrite(&bfh, sizeof(bfh), 1, bf);
                    fwrite(&bmi.bmiHeader, sizeof(bmi.bmiHeader), 1, bf);
                    fwrite(bits, 1, imgSize, bf);
                    fclose(bf);
                }
                SelectObject(mem, old);
                DeleteObject(dib);
                DeleteDC(mem);
            };

            HWND hTab = GetDlgItem(g.hwndSettings, IDC_TAB_MAIN);
            HWND hSrc = GetDlgItem(g.hwndSettings, IDC_CB_SOURCE);
            HWND hSlW = GetDlgItem(g.hwndSettings, IDC_SL_WIDTH);
            HWND hLang = GetDlgItem(g.hwndSettings, IDC_CB_LANG);
            HWND hChk = GetDlgItem(g.hwndSettings, IDC_CHK_CLICKTHRU);

            settingsStateOk =
                (SendDlgItemMessageW(g.hwndSettings, IDC_CB_FPS, CB_GETCURSEL, 0, 0) == 1) &&
                (IsDlgButtonChecked(g.hwndSettings, IDC_CHK_TOPMOST) == BST_CHECKED) &&
                (IsDlgButtonChecked(g.hwndSettings, IDC_CHK_CURSOR) == BST_CHECKED) &&
                (IsDlgButtonChecked(g.hwndSettings, IDC_CHK_EXCLUDE) == BST_CHECKED) &&
                (IsDlgButtonChecked(g.hwndSettings, IDC_CHK_CLICKTHRU) == BST_UNCHECKED);

            POINT pSrc = CenterInParent(g.hwndSettings, hSrc);
            POINT pSlW = CenterInParent(g.hwndSettings, hSlW);
            HWND hitSrc = ChildWindowFromPointEx(g.hwndSettings, pSrc, CWP_SKIPINVISIBLE);
            HWND hitSlW = ChildWindowFromPointEx(g.hwndSettings, pSlW, CWP_SKIPINVISIBLE);
            tab0HitOk = (hitSrc == hSrc) && (hitSlW == hSlW);
            bool tab0Ok = (TabCtrl_GetItemCount(hTab) == 2) &&
                          (IsWindowVisible(hSrc) != FALSE) &&
                          (IsWindowVisible(hLang) == FALSE) &&
                          tab0HitOk;
            if (dumpUiArg) SaveWindowBmp(g.hwndSettings, L"selftest_tab0.bmp");

            TabCtrl_SetCurSel(hTab, 1);
            SwitchSettingsTab(g.hwndSettings, 1);
            PumpMsgs(100);
            POINT pLang = CenterInParent(g.hwndSettings, hLang);
            POINT pChk  = CenterInParent(g.hwndSettings, hChk);
            HWND hitLang = ChildWindowFromPointEx(g.hwndSettings, pLang, CWP_SKIPINVISIBLE);
            HWND hitChk  = ChildWindowFromPointEx(g.hwndSettings, pChk, CWP_SKIPINVISIBLE);
            tab1HitOk = (hitLang == hLang) && (hitChk == hChk);
            bool tab1Ok = (IsWindowVisible(hSrc) == FALSE) &&
                          (IsWindowVisible(hLang) != FALSE) &&
                          tab1HitOk;
            if (dumpUiArg) SaveWindowBmp(g.hwndSettings, L"selftest_tab1.bmp");

            g.cfg.language = L"cs";
            ApplyLanguageToSettingsUi(g.hwndSettings);
            wchar_t csTitle[128] = {};
            GetWindowTextW(g.hwndSettings, csTitle, 128);
            bool csOk = (wcsstr(csTitle, L"Nastavení") != nullptr);

            g.cfg.language = L"en";
            ApplyLanguageToSettingsUi(g.hwndSettings);
            wchar_t enTitle[128] = {};
            GetWindowTextW(g.hwndSettings, enTitle, 128);
            bool enOk = (wcsstr(enTitle, L"Settings") != nullptr);

            passTabs = tab0Ok && tab1Ok && csOk && enOk;
            DestroyWindow(g.hwndSettings);
            PumpMsgs(50);
        }

        g.cfg = origCfg;

        std::wstring iniPath = GetIniPath();
        const std::wstring expectedSuffix = L"\\peekTrigger\\settings.ini";
        bool passIniPath = iniPath.size() >= expectedSuffix.size() &&
            _wcsicmp(iniPath.c_str() + (iniPath.size() - expectedSuffix.size()), expectedSuffix.c_str()) == 0;

        bool captureOk = (bk == CaptureBackend::DXGI || bk == CaptureBackend::GDI);
        bool allOk = captureOk && passOff && passOn && passAlpha &&
                     (!d3dCreated || (passD3dOff && passD3dOn)) &&
                     passI18n && passTabs && settingsStateOk && passIniPath;

        std::wstring outPath = GetExePath();
        size_t p = outPath.find_last_of(L"\\/");
        outPath = (p != std::wstring::npos ? outPath.substr(0, p + 1) : L"") + L"selftest.txt";
        FILE* f = _wfopen(outPath.c_str(), L"w, ccs=UTF-8");
        if (f) {
            fwprintf(f, L"monitors=%zu\n", g.monitors.size());
            for (const auto& m : g.monitors) {
                fwprintf(f, L"  [%d] %ls en=[%ls] cs=[%ls] %dx%d primary=%d work=(%ld,%ld,%ld,%ld)\n",
                         m.index, m.deviceName.c_str(),
                         m.friendlyLabel(GetLanguage(L"en")).c_str(),
                         m.friendlyLabel(GetLanguage(L"cs")).c_str(),
                         m.width(), m.height(), m.isPrimary ? 1 : 0,
                         m.workArea.left, m.workArea.top, m.workArea.right, m.workArea.bottom);
            }
            fwprintf(f, L"hotkey=%ls ok=%d err=%lu\n",
                     FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, Tr().hkUnset).c_str(),
                     g.hotkeyOk ? 1 : 0, (unsigned long)g.hotkeyErr);
            fwprintf(f, L"backend=%d (1=DXGI,2=GDI,3=Error)\n", (int)bk);
            fwprintf(f, L"dxgiStatus=%ls\n", g.capture.GetLastDxgiError().c_str());
            fwprintf(f, L"srcSize=%dx%d\n", sw, sh);
            fwprintf(f, L"pipRect=(%ld,%ld,%ld,%ld) size=%ldx%ld\n",
                     prc.left, prc.top, prc.right, prc.bottom,
                     prc.right - prc.left, prc.bottom - prc.top);
            fwprintf(f, L"clickThroughOff=%ls (hit=%p pip=%p ex=0x%llX)\n",
                     passOff ? L"PASS" : L"FAIL", hitOff, g.hwndPip, (unsigned long long)exOff);
            wchar_t hitCls[128] = {};
            if (hitOn) GetClassNameW(hitOn, hitCls, 128);
            fwprintf(f, L"clickThroughOn=%ls (hit=%p [%ls] bg=%p ex=0x%llX)\n",
                     passOn ? L"PASS" : L"FAIL", hitOn, hitCls, hwndBg, (unsigned long long)exOn);
            fwprintf(f, L"opacity60=%ls (alpha=%u flags=0x%lX)\n",
                     passAlpha ? L"PASS" : L"FAIL", (unsigned)gotAlpha, (unsigned long)gotFlags);
            fwprintf(f, L"d3d11DiscardSwapchain=%ls (hr=0x%08lX)\n",
                     d3dCreated ? L"CREATED" : L"SKIPPED", (unsigned long)d3dHr);
            if (d3dCreated) {
                wchar_t d3dHitCls[128] = {};
                if (hitD3dOn) GetClassNameW(hitD3dOn, d3dHitCls, 128);
                fwprintf(f, L"d3dClickThroughOff=%ls (hit=%p pip=%p)\n",
                         passD3dOff ? L"PASS" : L"FAIL", hitD3dOff, g.hwndPip);
                fwprintf(f, L"d3dClickThroughOn=%ls (hit=%p [%ls] bg=%p)\n",
                         passD3dOn ? L"PASS" : L"FAIL", hitD3dOn, d3dHitCls, hwndBg);
            }
            fwprintf(f, L"i18n=%ls (count=%d default=%ls)\n",
                     passI18n ? L"PASS" : L"FAIL", GetLanguageCount(), GetLanguageByIndex(0).code);
            fwprintf(f, L"settingsTabs=%ls (tab0Hit=%ls tab1Hit=%ls)\n",
                     passTabs ? L"PASS" : L"FAIL",
                     tab0HitOk ? L"PASS" : L"FAIL",
                     tab1HitOk ? L"PASS" : L"FAIL");
            fwprintf(f, L"settingsState=%ls\n", settingsStateOk ? L"PASS" : L"FAIL");
            fwprintf(f, L"iniPath=%ls (%ls)\n", iniPath.c_str(), passIniPath ? L"PASS" : L"FAIL");
            fwprintf(f, L"OVERALL=%ls\n", allOk ? L"PASS" : L"FAIL");
            fclose(f);
        }
        UnregisterHotKey(g.hwndHost, HOTKEY_ID_TOGGLE);
        RemoveTrayIcon();
        DestroyWindow(g.hwndPip);
        DestroyWindow(g.hwndHost);
        if (hMutex) CloseHandle(hMutex);
        return allOk ? 0 : 2;
    }

    if (g.cfg.startVisible || showNowArg) {
        ShowPip();
    }

    if (openSettingsArg) {
        OpenSettingsWindow();
    } else if (!g.hotkeyOk) {
        const LangPack& L = Tr();
        std::wstring hk = FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset);
        wchar_t msg[320];
        swprintf(msg, 320, L.balloonHotkeyBusyFmt, hk.c_str());
        ShowTrayBalloon(L.appName, msg, NIIF_WARNING);
    } else if (GetFileAttributesW(GetIniPath().c_str()) == INVALID_FILE_ATTRIBUTES) {
        // First run: save default config and show a helpful tip
        SaveConfig(g.cfg);
        const LangPack& L = Tr();
        std::wstring hk = FormatHotkey(g.cfg.hotkeyMods, g.cfg.hotkeyVk, L.hkUnset);
        wchar_t msg[320];
        swprintf(msg, 320, L.balloonReadyFmt, hk.c_str());
        ShowTrayBalloon(L.balloonReadyTitle, msg, NIIF_INFO);
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (g.hwndSettings && IsWindow(g.hwndSettings) && !g.capturingHotkey) {
            if (IsDialogMessageW(g.hwndSettings, &msg)) continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g.uiFont) DeleteObject(g.uiFont);
    if (g.uiFontBold) DeleteObject(g.uiFontBold);
    if (g.hwndPip && IsWindow(g.hwndPip)) DestroyWindow(g.hwndPip);
    if (hMutex) CloseHandle(hMutex);
    return (int)msg.wParam;
}
