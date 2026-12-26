#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstdio>

struct MonitorInfoEx {
    HMONITOR     handle = nullptr;
    std::wstring deviceName;   // e.g. "\\\\.\\DISPLAY1"
    RECT         bounds{};     // full virtual desktop rect
    RECT         workArea{};   // excluding taskbar
    bool         isPrimary = false;
    int          index = 0;    // 1-based
    std::wstring positionHint;

    int width() const  { return bounds.right - bounds.left; }
    int height() const { return bounds.bottom - bounds.top; }

    std::wstring friendlyLabel() const {
        wchar_t buf[192];
        if (isPrimary) {
            swprintf(buf, 192, L"Monitor %d – %d×%d (hlavní)", index, width(), height());
        } else if (!positionHint.empty()) {
            swprintf(buf, 192, L"Monitor %d – %d×%d (vedlejší, %ls)",
                     index, width(), height(), positionHint.c_str());
        } else {
            swprintf(buf, 192, L"Monitor %d – %d×%d (vedlejší)", index, width(), height());
        }
        return buf;
    }
};

inline BOOL CALLBACK EnumMonitorsProc(HMONITOR hMon, HDC, LPRECT, LPARAM lParam) {
    auto* list = reinterpret_cast<std::vector<MonitorInfoEx>*>(lParam);
    MONITORINFOEXW mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(hMon, &mi)) return TRUE;

    MonitorInfoEx info;
    info.handle     = hMon;
    info.deviceName = mi.szDevice;
    info.bounds     = mi.rcMonitor;
    info.workArea   = mi.rcWork;
    info.isPrimary  = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
    list->push_back(info);
    return TRUE;
}

inline std::vector<MonitorInfoEx> EnumerateMonitors() {
    std::vector<MonitorInfoEx> list;
    EnumDisplayMonitors(nullptr, nullptr, EnumMonitorsProc, reinterpret_cast<LPARAM>(&list));
    RECT primBounds{};
    bool hasPrim = false;
    for (const auto& m : list) {
        if (m.isPrimary) {
            primBounds = m.bounds;
            hasPrim = true;
            break;
        }
    }
    if (!hasPrim && !list.empty()) {
        primBounds = list[0].bounds;
        hasPrim = true;
    }
    for (size_t i = 0; i < list.size(); ++i) {
        list[i].index = (int)i + 1;
        if (!list[i].isPrimary && hasPrim) {
            const RECT& b = list[i].bounds;
            std::wstring hint;
            if (b.right <= primBounds.left) {
                hint = L"vlevo";
            } else if (b.left >= primBounds.right) {
                hint = L"vpravo";
            }
            if (b.bottom <= primBounds.top) {
                hint = hint.empty() ? L"nahoře" : (hint + L" nahoře");
            } else if (b.top >= primBounds.bottom) {
                hint = hint.empty() ? L"dole" : (hint + L" dole");
            }
            list[i].positionHint = hint;
        }
    }
    return list;
}

inline int FindMonitorIndexByDevice(const std::vector<MonitorInfoEx>& mons, const std::wstring& dev) {
    if (dev.empty()) return -1;
    for (size_t i = 0; i < mons.size(); ++i) {
        if (_wcsicmp(mons[i].deviceName.c_str(), dev.c_str()) == 0) {
            return (int)i;
        }
    }
    return -1;
}

inline int PickDefaultSourceIndex(const std::vector<MonitorInfoEx>& mons) {
    if (mons.empty()) return -1;
    // Prefer the first secondary monitor so a dual-monitor user immediately gets something useful.
    for (size_t i = 0; i < mons.size(); ++i) {
        if (!mons[i].isPrimary) return (int)i;
    }
    return 0;
}

inline MonitorInfoEx ResolveSourceMonitor(const std::vector<MonitorInfoEx>& mons, const std::wstring& dev) {
    if (mons.empty()) return {};
    int idx = FindMonitorIndexByDevice(mons, dev);
    if (idx < 0) idx = PickDefaultSourceIndex(mons);
    return mons[idx];
}

inline MonitorInfoEx ResolveDisplayMonitor(const std::vector<MonitorInfoEx>& mons,
                                           int displayMode,
                                           const std::wstring& displayDev) {
    if (mons.empty()) return {};
    if (displayMode == 1) { // cursor monitor
        POINT pt{};
        GetCursorPos(&pt);
        HMONITOR hm = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
        for (const auto& m : mons) {
            if (m.handle == hm) return m;
        }
    } else if (displayMode == 2) { // specific
        int idx = FindMonitorIndexByDevice(mons, displayDev);
        if (idx >= 0) return mons[idx];
    }
    // Primary fallback
    for (const auto& m : mons) {
        if (m.isPrimary) return m;
    }
    return mons[0];
}
