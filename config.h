#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shlobj.h>
#include <string>
#include <cstdio>

#ifndef MOD_NOREPEAT
#define MOD_NOREPEAT 0x4000
#endif

enum class TargetDisplayMode : int {
    Primary = 0,
    Cursor  = 1,
    Specific = 2
};

struct AppConfig {
    // UI language code (default: "en")
    std::wstring language = L"en";

    // Capture source monitor device name (e.g. "\\\\.\\DISPLAY2"). Empty = auto (first non-primary or primary).
    std::wstring sourceDevice;
    // Where to place the bottom-right PiP window.
    int displayMode = (int)TargetDisplayMode::Primary;
    std::wstring displayDevice; // used when displayMode == Specific

    // Global hotkey (default: Ctrl + Alt + M)
    UINT hotkeyMods = MOD_CONTROL | MOD_ALT;
    UINT hotkeyVk   = 'M';

    // Geometry & appearance
    int  pipWidth          = 400;   // logical/physical px (height auto by aspect ratio)
    int  margin            = 16;    // px from bottom-right work-area edge
    int  opacityPct        = 100;   // 25..100
    int  fps               = 30;    // 15, 30, 60

    bool alwaysOnTop       = true;
    bool clickThrough      = false;
    bool showCursor        = true;
    bool excludeFromCap    = true;
    bool startWithWindows  = false;
    bool startVisible      = false;
};

inline std::wstring GetExePath() {
    wchar_t buf[1024] = {};
    DWORD n = GetModuleFileNameW(nullptr, buf, 1024);
    if (n >= 1024) n = 1023;
    return std::wstring(buf, n);
}

inline std::wstring GetConfigDir() {
    wchar_t buf[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, buf)) && buf[0] != 0) {
        std::wstring dir = buf;
        if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') dir += L'\\';
        return dir + L"peekTrigger";
    }
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        std::wstring dir = buf;
        if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') dir += L'\\';
        return dir + L"peekTrigger";
    }
    std::wstring exe = GetExePath();
    size_t pos = exe.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? exe.substr(0, pos) : L".";
}

inline std::wstring GetIniPath() {
    return GetConfigDir() + L"\\settings.ini";
}

inline std::wstring GetLegacyIniPath() {
    std::wstring exe = GetExePath();
    size_t pos = exe.find_last_of(L"\\/");
    std::wstring dir = (pos != std::wstring::npos) ? exe.substr(0, pos + 1) : L".\\";
    return dir + L"MonitorPiP.ini";
}

inline bool IsAutostartEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    wchar_t val[MAX_PATH * 2] = {};
    DWORD sz = sizeof(val);
    DWORD type = 0;
    LONG rc = RegQueryValueExW(hKey, L"MonitorPiP", nullptr, &type, (LPBYTE)val, &sz);
    RegCloseKey(hKey);
    return rc == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && val[0] != 0;
}

inline bool SetAutostartEnabled(bool enabled) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    LONG rc = ERROR_SUCCESS;
    if (enabled) {
        std::wstring cmd = L"\"" + GetExePath() + L"\"";
        rc = RegSetValueExW(hKey, L"MonitorPiP", 0, REG_SZ,
                            (const BYTE*)cmd.c_str(),
                            (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        rc = RegDeleteValueW(hKey, L"MonitorPiP");
        if (rc == ERROR_FILE_NOT_FOUND) rc = ERROR_SUCCESS;
    }
    RegCloseKey(hKey);
    return rc == ERROR_SUCCESS;
}

inline std::wstring ReadIniString(const std::wstring& path, const wchar_t* section,
                                  const wchar_t* key, const wchar_t* defVal) {
    wchar_t buf[512] = {};
    GetPrivateProfileStringW(section, key, defVal, buf, 512, path.c_str());
    return std::wstring(buf);
}

inline void WriteIniInt(const std::wstring& path, const wchar_t* section,
                        const wchar_t* key, int value) {
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", value);
    WritePrivateProfileStringW(section, key, buf, path.c_str());
}

inline void ClampConfig(AppConfig& c) {
    if (c.language.empty()) c.language = L"en";
    if (c.pipWidth < 160) c.pipWidth = 160;
    if (c.pipWidth > 1280) c.pipWidth = 1280;
    if (c.margin < 0) c.margin = 0;
    if (c.margin > 200) c.margin = 200;
    if (c.opacityPct < 25) c.opacityPct = 25;
    if (c.opacityPct > 100) c.opacityPct = 100;
    if (c.fps != 15 && c.fps != 30 && c.fps != 60) c.fps = 30;
    if (c.displayMode < 0 || c.displayMode > 2) c.displayMode = 0;
    if (c.hotkeyVk == 0) {
        c.hotkeyMods = MOD_CONTROL | MOD_ALT;
        c.hotkeyVk = 'M';
    }
}

inline AppConfig LoadConfig() {
    AppConfig c;
    std::wstring path = GetIniPath();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wstring legacy = GetLegacyIniPath();
        if (GetFileAttributesW(legacy.c_str()) != INVALID_FILE_ATTRIBUTES) {
            path = legacy;
        }
    }
    const wchar_t* sec = L"MonitorPiP";

    c.language         = ReadIniString(path, sec, L"Language", L"en");
    c.sourceDevice     = ReadIniString(path, sec, L"SourceDevice", L"");
    c.displayMode      = GetPrivateProfileIntW(sec, L"DisplayMode", c.displayMode, path.c_str());
    c.displayDevice    = ReadIniString(path, sec, L"DisplayDevice", L"");
    c.hotkeyMods       = (UINT)GetPrivateProfileIntW(sec, L"HotkeyMods", (int)c.hotkeyMods, path.c_str());
    c.hotkeyVk         = (UINT)GetPrivateProfileIntW(sec, L"HotkeyVk", (int)c.hotkeyVk, path.c_str());
    c.pipWidth         = GetPrivateProfileIntW(sec, L"PipWidth", c.pipWidth, path.c_str());
    c.margin           = GetPrivateProfileIntW(sec, L"Margin", c.margin, path.c_str());
    c.opacityPct       = GetPrivateProfileIntW(sec, L"Opacity", c.opacityPct, path.c_str());
    c.fps              = GetPrivateProfileIntW(sec, L"FPS", c.fps, path.c_str());
    c.alwaysOnTop      = GetPrivateProfileIntW(sec, L"AlwaysOnTop", 1, path.c_str()) != 0;
    c.clickThrough     = GetPrivateProfileIntW(sec, L"ClickThrough", 0, path.c_str()) != 0;
    c.showCursor       = GetPrivateProfileIntW(sec, L"ShowCursor", 1, path.c_str()) != 0;
    c.excludeFromCap   = GetPrivateProfileIntW(sec, L"ExcludeFromCapture", 1, path.c_str()) != 0;
    c.startVisible     = GetPrivateProfileIntW(sec, L"StartVisible", 0, path.c_str()) != 0;
    c.startWithWindows = IsAutostartEnabled();

    ClampConfig(c);
    return c;
}

inline void SaveConfig(const AppConfig& raw) {
    AppConfig c = raw;
    ClampConfig(c);
    std::wstring dir = GetConfigDir();
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    std::wstring path = GetIniPath();
    const wchar_t* sec = L"MonitorPiP";

    WritePrivateProfileStringW(sec, L"Language", c.language.c_str(), path.c_str());
    WritePrivateProfileStringW(sec, L"SourceDevice", c.sourceDevice.c_str(), path.c_str());
    WriteIniInt(path, sec, L"DisplayMode", c.displayMode);
    WritePrivateProfileStringW(sec, L"DisplayDevice", c.displayDevice.c_str(), path.c_str());
    WriteIniInt(path, sec, L"HotkeyMods", (int)c.hotkeyMods);
    WriteIniInt(path, sec, L"HotkeyVk", (int)c.hotkeyVk);
    WriteIniInt(path, sec, L"PipWidth", c.pipWidth);
    WriteIniInt(path, sec, L"Margin", c.margin);
    WriteIniInt(path, sec, L"Opacity", c.opacityPct);
    WriteIniInt(path, sec, L"FPS", c.fps);
    WriteIniInt(path, sec, L"AlwaysOnTop", c.alwaysOnTop ? 1 : 0);
    WriteIniInt(path, sec, L"ClickThrough", c.clickThrough ? 1 : 0);
    WriteIniInt(path, sec, L"ShowCursor", c.showCursor ? 1 : 0);
    WriteIniInt(path, sec, L"ExcludeFromCapture", c.excludeFromCap ? 1 : 0);
    WriteIniInt(path, sec, L"StartVisible", c.startVisible ? 1 : 0);
    if (c.startWithWindows != IsAutostartEnabled()) {
        SetAutostartEnabled(c.startWithWindows);
    }
}

inline std::wstring VkToName(UINT vk) {
    if (vk == 0) return L"";
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::wstring(1, (wchar_t)vk);
    }
    if (vk >= VK_F1 && vk <= VK_F24) {
        wchar_t b[16];
        swprintf(b, 16, L"F%u", vk - VK_F1 + 1);
        return b;
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        wchar_t b[16];
        swprintf(b, 16, L"Num %u", vk - VK_NUMPAD0);
        return b;
    }
    switch (vk) {
        case VK_SPACE:     return L"Space";
        case VK_TAB:       return L"Tab";
        case VK_RETURN:    return L"Enter";
        case VK_ESCAPE:    return L"Esc";
        case VK_BACK:      return L"Backspace";
        case VK_INSERT:    return L"Insert";
        case VK_DELETE:    return L"Delete";
        case VK_HOME:      return L"Home";
        case VK_END:       return L"End";
        case VK_PRIOR:     return L"PageUp";
        case VK_NEXT:      return L"PageDown";
        case VK_UP:        return L"Up";
        case VK_DOWN:      return L"Down";
        case VK_LEFT:      return L"Left";
        case VK_RIGHT:     return L"Right";
        case VK_OEM_3:     return L"~";
        case VK_OEM_MINUS: return L"-";
        case VK_OEM_PLUS:  return L"=";
        case VK_OEM_4:     return L"[";
        case VK_OEM_6:     return L"]";
        case VK_OEM_5:     return L"\\";
        case VK_OEM_1:     return L";";
        case VK_OEM_7:     return L"'";
        case VK_OEM_COMMA: return L",";
        case VK_OEM_PERIOD:return L".";
        case VK_OEM_2:     return L"/";
        case VK_SNAPSHOT:  return L"PrintScreen";
        case VK_PAUSE:     return L"Pause";
        case VK_SCROLL:    return L"ScrollLock";
        case VK_MULTIPLY:  return L"Num *";
        case VK_ADD:       return L"Num +";
        case VK_SUBTRACT:  return L"Num -";
        case VK_DECIMAL:   return L"Num .";
        case VK_DIVIDE:    return L"Num /";
        default: break;
    }
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    if (scan) {
        wchar_t name[64] = {};
        if (GetKeyNameTextW((LONG)(scan << 16), name, 64) > 0) {
            return name;
        }
    }
    wchar_t hex[16];
    swprintf(hex, 16, L"0x%02X", vk);
    return hex;
}

inline std::wstring FormatHotkey(UINT mods, UINT vk, const wchar_t* unsetText = L"Not set") {
    if (vk == 0) return unsetText ? unsetText : L"Not set";
    std::wstring s;
    if (mods & MOD_CONTROL) s += L"Ctrl + ";
    if (mods & MOD_ALT)     s += L"Alt + ";
    if (mods & MOD_SHIFT)   s += L"Shift + ";
    if (mods & MOD_WIN)     s += L"Win + ";
    s += VkToName(vk);
    return s;
}
