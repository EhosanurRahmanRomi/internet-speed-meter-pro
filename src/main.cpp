// NetPulse 2.1.1 | Native Windows network monitor | MIT license
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
// WinSock must precede windows.h; Windows base types precede UI headers.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <sstream>
#include "core.h"
#include "widget_model.h"
#include "bluetooth_win.h"
#include "bluecaster_win.h"
using namespace Gdiplus;
using std::wstring;

constexpr wchar_t APP[] = L"NetPulse";
constexpr UINT TRAY = WM_APP + 1;
constexpr UINT ACTIVATE_APP = WM_APP + 2;
constexpr UINT QUIT_APP = WM_APP + 3;
constexpr int MIN_FONT = 8, MAX_FONT = 72, MAX_FRAME_WIDTH = 1400, MAX_FRAME_HEIGHT = 600;
struct Settings {
    bool light = false, widget = true, topmost = true, transparent = false, clickThrough = false,
         locked = false;
    bool horizontal = true, bold = false, miniGraph = false, closeToTray = true, startHidden = false;
    bool bluetooth = false, exactSize = false, blueCaster = false, encoderRate = false;
    int interval = 1000, unit = np::AutoBytes, fontSize = 12, backgroundOpacity = 35, historySeconds = 120,
        resetDay = 1;
    bool italic = false, underline = false, shadow = false;
    int textOpacity = 100, columnGap = 10, rowGap = 0;
    int settingsVersion = 5, borderWidth = 0, padding = 3, frameWidth = 0, frameHeight = 0;
    int widgetX = INT_MIN, widgetY = INT_MIN;
    double capGiB = 0;
    COLORREF download = RGB(59, 211, 178), upload = RGB(163, 143, 255), background = RGB(19, 24, 35),
             text = RGB(229, 243, 250), borderColor = RGB(83, 122, 150);
    wstring font = L"Segoe UI", adapter = L"auto";
} cfg;
struct Adapter {
    wstring id, name, description, ip, mac;
    ULONG index = 0, type = 0;
    bool up = false, physical = false;
    ULONG64 link = 0, in = 0, out = 0;
};
struct Sample {
    double down, up, time;
};
HINSTANCE instance;
HWND mainWindow = nullptr, widgetWindow = nullptr;
HFONT uiFont = nullptr;
HBRUSH editBrush = nullptr;
ULONG_PTR gdiToken;
HICON appIcon = nullptr;
UINT taskbarCreated = 0;
float dpiScale = 1;
float layoutWidth = 0, layoutHeight = 0;
constexpr int textTab = 4;
int page = 0, settingsTab = textTab, historyOffset = 0;
bool quitting = false, paused = false, trayReady = false;
bool settingsFailed = false, usageFailed = false, movingWidget = false;
wstring dataDir, settingsPath, usagePath;
DWORD counterError = 0;
std::vector<Adapter> adapters;
std::map<std::string, np::Usage> usage;
std::deque<Sample> samples;
np::Sampler sampler;
np::Delta current;
uint64_t sessionDown = 0, sessionUp = 0;
double peakDown = 0, peakUp = 0;
ULONGLONG lastTick = 0, lastSave = 0, lastDetails = 0;
wstring selectedLabel = L"Waiting for an adapter";
std::string lastAlertCycle;
NOTIFYICONDATAW tray{};
struct Control {
    HWND hwnd;
    int id;
};
std::vector<Control> controls;
std::vector<wstring> comboAdapters;
COLORREF customColors[16]{};
bool backgroundLaunch = false, requestDashboard = false, firstRun = false;
int trayRetries = 0;
DWORD widgetError = 0;
np::BluetoothMeter bluetoothMeter;
np::BlueCasterMeter blueMeter;
np::BlueReading blue;
double mediaKbps = -1;
void enableMeter(bool manual) {
    if (!cfg.bluetooth || !cfg.blueCaster) blueMeter.stop();
    if (!cfg.bluetooth || cfg.blueCaster) bluetoothMeter.requestStop();
    if (!cfg.bluetooth) return;
    if (cfg.blueCaster) blueMeter.start();
    else if (manual) bluetoothMeter.start();
}
double bluetoothKbps = 0;
uint64_t bluetoothBytes = 0;
unsigned bluetoothGeneration = 0;
np::BluetoothState bluetoothDisplayState = np::BluetoothState::Off;
ULONGLONG bluetoothTick = 0;
SIZE renderedSize{};
bool rebuildingControls = false;
void renderWidget();
void applyWidget(bool place = false);
void bringMain();
const std::vector<int> unitChoices = {np::AutoBytes, np::Bytes,     np::KiloBytes, np::MegaBytes,
                                      np::GigaBytes, np::AutoBits,  np::Kbits,     np::Mbits,
                                      np::Gbits,     np::KibiBytes, np::MebiBytes};

int px(float n) {
    return int(n * dpiScale + .5f);
}
float windowScale(HWND window) {
    return std::max(96u, GetDpiForWindow(window)) / 96.f;
}
void updateLayoutSize(RECT bounds) {
    const float native = windowScale(mainWindow);
    dpiScale = std::max(.35f, std::min({native, bounds.right / 940.f, bounds.bottom / 650.f}));
    layoutWidth = bounds.right / dpiScale;
    layoutHeight = bounds.bottom / dpiScale;
}
wstring bluetoothLabel() {
    if (cfg.blueCaster && blue.ldac && !paused && mediaKbps >= 0)
        return cfg.encoderRate ? L"LDAC" : L"BT";
    return L"BT";
}
wstring bluetoothStatus() {
    if (cfg.bluetooth && cfg.blueCaster) {
        if (paused) return L"Paused";
        if (!blue.connected) return L"Waiting for BlueCaster";
        if (!blue.streaming) return L"Waiting for Bluetooth audio";
        if (mediaKbps < 0) return L"Waiting for link data";
        return blue.ldac ? L"BlueCaster  ·  LDAC" : L"BlueCaster  ·  Bluetooth audio";
    }
    switch (bluetoothDisplayState) {
    case np::BluetoothState::Off: return L"Off";
    case np::BluetoothState::Manual: return L"Click Start Bluetooth capture";
    case np::BluetoothState::Starting: return L"Starting capture. Approve Windows if prompted.";
    case np::BluetoothState::NoDriver: return L"Install USBPcap or restart Windows after installing it";
    case np::BluetoothState::NoAdapter: return L"No unique USB Bluetooth adapter found";
    case np::BluetoothState::NoHeadset: return L"Pair your WH-1000XM6 in Windows";
    case np::BluetoothState::Reconnect: return L"Reconnect WH-1000XM6 once, then play audio";
    case np::BluetoothState::Live: return L"Measuring outgoing data to WH-1000XM6";
    case np::BluetoothState::Failed: return L"Capture stopped. Click Start to retry.";
    }
    return L"Off";
}
wstring bluetoothReading() {
    if (cfg.blueCaster && cfg.encoderRate) {
        if (paused || mediaKbps < 0 || !blue.encoder) return L"— kbps";
        return std::to_wstring(blue.encoder) + L" kbps";
    }
    if (paused || bluetoothDisplayState != np::BluetoothState::Live)
        return L"— kbps";
    wchar_t buf[32]{};
    swprintf(buf, std::size(buf), L"%.0f kbps", bluetoothKbps);
    return buf;
}
wstring bluetoothDetail() {
    if (!cfg.blueCaster || paused || mediaKbps < 0) return bluetoothStatus();
    wstring text = L"Media " + std::to_wstring(int(mediaKbps + .5)) + L" kbps";
    if (blue.encoder) text += L"  ·  LDAC " + std::to_wstring(blue.encoder) + L" kbps";
    return text;
}
void sampleBluetooth(ULONGLONG now) {
    blue = cfg.blueCaster && cfg.bluetooth ? blueMeter.read() : np::BlueReading{};
    mediaKbps = blue.rate(now, cfg.interval);
    if (cfg.bluetooth && cfg.blueCaster) {
        bluetoothDisplayState = mediaKbps >= 0 ? np::BluetoothState::Live : np::BluetoothState::Starting;
        bluetoothKbps = mediaKbps;
        return;
    }
    if (!cfg.bluetooth) {
        bluetoothDisplayState = np::BluetoothState::Off;
        return;
    }
    auto state = bluetoothMeter.state();
    auto generation = bluetoothMeter.generation();
    auto count = bluetoothMeter.bytes();
    bluetoothDisplayState = state == np::BluetoothState::Off ? np::BluetoothState::Manual : state;
    if (state == np::BluetoothState::Live && generation == bluetoothGeneration &&
        bluetoothTick && now > bluetoothTick && now - bluetoothTick <= 10000 && count >= bluetoothBytes)
        bluetoothKbps = double(count - bluetoothBytes) * 8. / double(now - bluetoothTick);
    else
        bluetoothKbps = 0;
    bluetoothBytes = count;
    bluetoothTick = now;
    bluetoothGeneration = generation;
}
Color col(COLORREF c, BYTE a = 255) {
    return Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}
struct Theme {
    Color bg, side, card, border, fg, muted, accent, selected;
};
Theme theme() {
    if (cfg.light)
        return {Color(244, 246, 251), Color(255, 255, 255), Color(255, 255, 255), Color(221, 226, 237),
                Color(24, 34, 52),    Color(98, 110, 132),  Color(109, 80, 225),  Color(237, 231, 255)};
    return {Color(9, 15, 24),    Color(12, 22, 34),    Color(16, 28, 43),    Color(38, 60, 80),
            Color(229, 243, 250), Color(154, 178, 198), Color(72, 229, 205), Color(22, 58, 64)};
}
void fill(Graphics &g, float x, float y, float w, float h, Color c) {
    SolidBrush b(c);
    g.FillRectangle(&b, x, y, w, h);
}
void roundRect(Graphics &g, float x, float y, float w, float h, float r, Color c,
               Color border = Color(0, 0, 0, 0)) {
    if (w <= 0 || h <= 0)
        return;
    GraphicsPath p;
    r = std::min(r, std::min(w, h) / 2);
    float d = 2 * r;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
    SolidBrush b(c);
    g.FillPath(&b, &p);
    if (border.GetA()) {
        Pen pen(border);
        g.DrawPath(&pen, &p);
    }
}
void text(Graphics &g, const wstring &s, float x, float y, float w, float h, float size, Color c,
          bool bold = false, StringAlignment align = StringAlignmentNear,
          const wchar_t *family = L"Segoe UI") {
    Font font(family, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    SolidBrush b(c);
    StringFormat f;
    f.SetAlignment(align);
    f.SetLineAlignment(StringAlignmentCenter);
    f.SetTrimming(StringTrimmingEllipsisCharacter);
    f.SetFormatFlags(StringFormatFlagsNoWrap);
    g.DrawString(s.c_str(), int(s.size()), &font, RectF(x, y, w, h), &f, &b);
}
wstring widen(const std::string &s) {
    return wstring(s.begin(), s.end());
}
std::string today() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    char b[16];
    snprintf(b, sizeof(b), "%04d-%02d-%02d", t.wYear, t.wMonth, t.wDay);
    return b;
}
std::string cycle() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    return np::cycleStart(t.wYear, t.wMonth, t.wDay, cfg.resetDay);
}
np::Usage totalSince(const std::string &start) {
    np::Usage v;
    for (auto &[d, u] : usage)
        if (d >= start && d <= today()) {
            v.down += u.down;
            v.up += u.up;
        }
    return v;
}
wstring hexColor(COLORREF c) {
    wchar_t b[12];
    swprintf(b, 12, L"#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
    return b;
}
std::string readBytes(const wstring &path) {
    FILE *f = _wfopen(path.c_str(), L"rb");
    if (!f)
        return {};
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    if (n < 0 || n > 20000000) {
        fclose(f);
        return {};
    };
    std::string s(n, '\0');
    s.resize(fread(s.data(), 1, s.size(), f));
    fclose(f);
    return s;
}
bool writeAtomic(const wstring &path, const void *bytes, size_t size) {
    wstring temp = path + L".tmp";
    HANDLE h =
        CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = WriteFile(h, bytes, (DWORD)size, &written, nullptr) && written == size;
    if (ok)
        ok = FlushFileBuffers(h) != FALSE;
    CloseHandle(h);
    if (ok)
        ok = MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) !=
             FALSE;
    if (!ok)
        DeleteFileW(temp.c_str());
    return ok;
}
void saveUsage() {
    auto s = np::usageCSV(usage);
    usageFailed = !writeAtomic(usagePath, s.data(), s.size());
    lastSave = GetTickCount64();
}
wstring ini(const wchar_t *key, const wchar_t *def) {
    wchar_t b[1024];
    GetPrivateProfileStringW(L"NetPulse", key, def, b, 1024, settingsPath.c_str());
    return b;
}
int iniInt(const wchar_t *key, int def) {
    return GetPrivateProfileIntW(L"NetPulse", key, def, settingsPath.c_str());
}
void loadSettings() {
    // Individual keys make settings.ini intentionally easy to edit and back up.
    cfg.light = iniInt(L"light", 0);
    cfg.widget = iniInt(L"widget", 1);
    cfg.topmost = iniInt(L"topmost", 1);
    cfg.transparent = iniInt(L"transparent", 0);
    cfg.clickThrough = iniInt(L"clickThrough", 0);
    cfg.locked = iniInt(L"locked", 0);
    cfg.horizontal = iniInt(L"horizontal", 1);
    cfg.bold = iniInt(L"bold", 0);
    cfg.italic = iniInt(L"italic", 0);
    cfg.underline = iniInt(L"underline", 0);
    cfg.shadow = iniInt(L"shadow", 0);
    cfg.textOpacity = std::clamp(iniInt(L"textOpacity", 100), 10, 100);
    cfg.columnGap = std::clamp(iniInt(L"columnGap", 10), 0, 32);
    cfg.rowGap = std::clamp(iniInt(L"rowGap", 0), 0, 32);
    cfg.miniGraph = iniInt(L"miniGraph", 0);
    cfg.closeToTray = iniInt(L"closeToTray", 1);
    cfg.startHidden = iniInt(L"settingsVersion", 0) >= 3 && iniInt(L"startHidden", 0);
    cfg.bluetooth = iniInt(L"bluetooth", 0);
    auto core = dataDir + L"\\..\\BlueCaster\\bluecaster-core.exe";
    cfg.blueCaster = iniInt(L"blueCaster", GetFileAttributesW(core.c_str()) != INVALID_FILE_ATTRIBUTES);
    cfg.encoderRate = iniInt(L"encoderRate", 0);
    cfg.exactSize = iniInt(L"exactSize", 0);
    cfg.interval = std::clamp(iniInt(L"interval", 1000), 250, 3000);
    cfg.unit = std::clamp(iniInt(L"unit", np::AutoBytes), 0, int(np::GigaBytes));
    cfg.fontSize = std::clamp(iniInt(L"fontSize", 12), MIN_FONT, MAX_FONT);
    cfg.backgroundOpacity = std::clamp(iniInt(L"backgroundOpacity", iniInt(L"opacity", 35)), 0, 100);
    cfg.historySeconds = std::clamp(iniInt(L"historySeconds", 120), 30, 300);
    cfg.resetDay = std::clamp(iniInt(L"resetDay", 1), 1, 28);
    cfg.widgetX = iniInt(L"widgetX", INT_MIN);
    cfg.widgetY = iniInt(L"widgetY", INT_MIN);
    cfg.borderWidth = std::clamp(iniInt(L"borderWidth", 0), 0, 8);
    cfg.padding = std::clamp(iniInt(L"padding", 3), 0, 24);
    cfg.frameWidth = std::clamp(iniInt(L"frameWidth", 0), 0, MAX_FRAME_WIDTH);
    cfg.frameHeight = std::clamp(iniInt(L"frameHeight", 0), 0, MAX_FRAME_HEIGHT);
    cfg.borderColor = iniInt(L"borderColor", cfg.borderColor) & 0xffffff;
    // One-time migration addresses the user's 1.0 defaults; retain history,
    // adapter choice, font and colors. Future 1.1 launches respect saved choices.
    if (GetFileAttributesW(settingsPath.c_str()) != INVALID_FILE_ATTRIBUTES && iniInt(L"settingsVersion", 0) < 2) {
        cfg.unit = np::AutoBytes;
        cfg.transparent = true;
        cfg.miniGraph = false;
        cfg.borderWidth = 0;
        cfg.padding = 3;
        cfg.frameWidth = cfg.frameHeight = 0;
        cfg.startHidden = false;
        cfg.backgroundOpacity = 35;
        cfg.widget = true;
    }
    cfg.font = ini(L"font", L"Segoe UI");
    cfg.adapter = ini(L"adapter", L"auto");
    cfg.download = iniInt(L"download", cfg.download) & 0xffffff;
    cfg.upload = iniInt(L"upload", cfg.upload) & 0xffffff;
    cfg.background = iniInt(L"background", cfg.background) & 0xffffff;
    cfg.text = iniInt(L"text", cfg.text) & 0xffffff;
    try {
        cfg.capGiB = std::stod(ini(L"capGiB", L"0"));
        if (!std::isfinite(cfg.capGiB))
            cfg.capGiB = 0;
        cfg.capGiB = std::clamp(cfg.capGiB, 0., 100000.);
    } catch (...) {
        cfg.capGiB = 0;
    }
}
void saveSettings() {
    std::wostringstream s;
    s << L"[NetPulse]\r\n";
#define WRITE(n) s << L"" #n << L"=" << cfg.n << L"\r\n"
    WRITE(settingsVersion);
    WRITE(borderWidth);
    WRITE(padding);
    WRITE(frameWidth);
    WRITE(frameHeight);
    WRITE(borderColor);
    WRITE(light);
    WRITE(widget);
    WRITE(topmost);
    WRITE(transparent);
    WRITE(clickThrough);
    WRITE(locked);
    WRITE(horizontal);
    WRITE(bold);
    WRITE(italic);
    WRITE(underline);
    WRITE(shadow);
    WRITE(textOpacity);
    WRITE(columnGap);
    WRITE(rowGap);
    WRITE(miniGraph);
    WRITE(closeToTray);
    WRITE(startHidden);
    WRITE(bluetooth);
    WRITE(blueCaster);
    WRITE(encoderRate);
    WRITE(exactSize);
    WRITE(interval);
    WRITE(unit);
    WRITE(fontSize);
    WRITE(backgroundOpacity);
    WRITE(historySeconds);
    WRITE(resetDay);
    WRITE(widgetX);
    WRITE(widgetY);
    WRITE(capGiB);
    WRITE(font);
    WRITE(adapter);
    WRITE(download);
    WRITE(upload);
    WRITE(background);
    WRITE(text);
#undef WRITE
    auto content = L"\ufeff" + s.str();
    settingsFailed = !writeAtomic(settingsPath, content.data(), content.size() * sizeof(wchar_t));
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, settingsPath.c_str());
}
bool startupEnabled() {
    HKEY k;
    bool yes = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                      KEY_QUERY_VALUE, &k) == ERROR_SUCCESS) {
        yes = RegQueryValueExW(k, L"NetPulse", nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    if (!yes)
        return false;
    BYTE data[12]{};
    DWORD count = sizeof(data), type = 0;
    const LONG result = RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run",
        L"NetPulse", RRF_RT_REG_BINARY, &type, data, &count);
    return result != ERROR_SUCCESS || count == 0 || (data[0] != 3 && data[0] != 7);
}
void setStartup(bool enable) {
    HKEY k;
    LONG r = RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                             nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr);
    if (r == ERROR_SUCCESS) {
        wchar_t exe[32768];
        GetModuleFileNameW(nullptr, exe, 32768);
        wstring cmd = L"\"" + wstring(exe) + L"\" --background";
        r = enable
                ? RegSetValueExW(k, L"NetPulse", 0, REG_SZ, (BYTE *)cmd.c_str(), DWORD((cmd.size() + 1) * 2))
                : RegDeleteValueW(k, L"NetPulse");
        RegCloseKey(k);
    }
    if (r == ERROR_SUCCESS && enable) {
        // The user explicitly enabled startup from this app. Clear Explorer's
        // earlier decision for this one entry so the toggle matches actual sign-in.
        HKEY approval;
        if (RegOpenKeyExW(HKEY_CURRENT_USER,
                L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run",
                0, KEY_SET_VALUE, &approval) == ERROR_SUCCESS) {
            RegDeleteValueW(approval, L"NetPulse");
            RegCloseKey(approval);
        }
    }
    if (r != ERROR_SUCCESS && r != ERROR_FILE_NOT_FOUND)
        MessageBoxW(mainWindow, L"Windows could not change the startup setting.", APP, MB_ICONERROR);
}
void addTray() {
    tray = {};
    tray.cbSize = sizeof(tray);
    tray.hWnd = mainWindow;
    tray.uID = 1;
    tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
    tray.uCallbackMessage = TRAY;
    tray.hIcon = appIcon;
    wcscpy_s(tray.szTip, L"NetPulse | Live network monitor");
    trayReady = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
    if (trayReady) {
        KillTimer(mainWindow, 2);
        trayRetries = 0;
    } else
        SetTimer(mainWindow, 2, 2000, nullptr);
}
void notify(const wchar_t *title, const wchar_t *message) {
    tray.uFlags = NIF_INFO;
    wcsncpy_s(tray.szInfoTitle, title, _TRUNCATE);
    wcsncpy_s(tray.szInfo, message, _TRUNCATE);
    tray.dwInfoFlags = NIIF_INFO;
    Shell_NotifyIconW(NIM_MODIFY, &tray);
}
void refreshDetails() {
    ULONG size = 16384;
    std::vector<BYTE> buffer(size);
    ULONG result;
    for (int attempt = 0; attempt < 3; ++attempt) {
        result = GetAdaptersAddresses(
            AF_UNSPEC, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr,
            (IP_ADAPTER_ADDRESSES *)buffer.data(), &size);
        if (result != ERROR_BUFFER_OVERFLOW)
            break;
        buffer.resize(size);
    }
    if (result != NO_ERROR)
        return;
    for (auto *a = (IP_ADAPTER_ADDRESSES *)buffer.data(); a; a = a->Next)
        for (auto &row : adapters)
            if (a->IfIndex == row.index || a->Ipv6IfIndex == row.index) {
                row.ip = L"";
                for (auto *u = a->FirstUnicastAddress; u; u = u->Next) {
                    wchar_t host[128];
                    if (GetNameInfoW(u->Address.lpSockaddr, u->Address.iSockaddrLength, host, 128, nullptr, 0,
                                     NI_NUMERICHOST) == 0) {
                        if (!row.ip.empty())
                            row.ip += L"  ·  ";
                        row.ip += host;
                    }
                }
            }
}
void poll() {
    ULONGLONG tick = GetTickCount64();
    sampleBluetooth(tick);
    double dt = lastTick ? double(tick - lastTick) / 1000. : 0;
    lastTick = tick;
    PMIB_IF_TABLE2 table = nullptr;
    counterError = GetIfTable2(&table);
    std::map<wstring, np::Reading> now;
    std::vector<Adapter> next;
    if (counterError == NO_ERROR) {
        for (ULONG i = 0; i < table->NumEntries; i++) {
            auto &r = table->Table[i];
            if (r.Type == IF_TYPE_SOFTWARE_LOOPBACK || r.InterfaceAndOperStatusFlags.FilterInterface)
                continue;
            wchar_t guid[64];
            StringFromGUID2(r.InterfaceGuid, guid, 64);
            Adapter a;
            a.id = guid;
            a.index = r.InterfaceIndex;
            a.name = r.Alias;
            a.description = r.Description;
            a.up = r.OperStatus == IfOperStatusUp;
            a.physical = r.InterfaceAndOperStatusFlags.HardwareInterface;
            a.type = r.Type;
            a.link = r.ReceiveLinkSpeed;
            a.in = r.InOctets;
            a.out = r.OutOctets;
            for (ULONG j = 0; j < r.PhysicalAddressLength; j++) {
                wchar_t b[4];
                swprintf(b, 4, L"%02X", r.PhysicalAddress[j]);
                if (j)
                    a.mac += L":";
                a.mac += b;
            }
            for (auto &old : adapters)
                if (old.id == a.id)
                    a.ip = old.ip;
            now[a.id] = {r.InOctets, r.OutOctets, a.up};
            next.push_back(a);
        }
        FreeMibTable(table);
    }
    adapters = std::move(next);
    std::vector<wstring> selected;
    if (cfg.adapter == L"auto") {
        // Look up routes locally; these calls do not send packets to the addresses.
        DWORD best = 0;
        SOCKADDR_IN dest{};
        dest.sin_family = AF_INET;
        InetPtonW(AF_INET, L"1.1.1.1", &dest.sin_addr);
        GetBestInterfaceEx((sockaddr *)&dest, &best);
        auto found = std::find_if(adapters.begin(), adapters.end(),
                                  [&](const Adapter &a) { return a.index == best && a.up; });
        if (found == adapters.end()) {
            SOCKADDR_IN6 v6{};
            v6.sin6_family = AF_INET6;
            InetPtonW(AF_INET6, L"2606:4700:4700::1111", &v6.sin6_addr);
            GetBestInterfaceEx((sockaddr *)&v6, &best);
            found = std::find_if(adapters.begin(), adapters.end(),
                                 [&](const Adapter &a) { return a.index == best && a.up; });
        }
        if (found == adapters.end())
            found = std::find_if(adapters.begin(), adapters.end(),
                                 [](const Adapter &a) { return a.up && a.physical; });
        if (found != adapters.end()) {
            selected.push_back(found->id);
            selectedLabel = found->name;
        } else
            selectedLabel = L"No active adapter";
    } else if (cfg.adapter == L"physical") {
        for (auto &a : adapters)
            if (a.up && a.physical)
                selected.push_back(a.id);
        selectedLabel = L"All physical adapters";
    } else {
        selectedLabel = L"Selected adapter is unavailable";
        for (auto &a : adapters)
            if (a.id == cfg.adapter) {
                selected.push_back(a.id);
                selectedLabel = a.name + (a.up ? L"" : L" (disconnected)");
            }
    }
    auto delta = sampler.sample(now, dt, selected);
    current = paused ? np::Delta{} : delta;
    if (!paused) {
        sessionDown += current.received;
        sessionUp += current.sent;
        if (current.received || current.sent) {
            auto &u = usage[today()];
            u.down += current.received;
            u.up += current.sent;
        }
    }
    peakDown = std::max(peakDown, current.down);
    peakUp = std::max(peakUp, current.up);
    samples.push_back({current.down, current.up, double(tick) / 1000.});
    while (!samples.empty() && samples.front().time < double(tick) / 1000. - 300)
        samples.pop_front();
    if (page == 2 && IsWindowVisible(mainWindow) && tick - lastDetails > 10000) {
        refreshDetails();
        lastDetails = tick;
    }
    if (tick - lastSave > 15000)
        saveUsage();
    if (cfg.capGiB > 0) {
        auto u = totalSince(cycle());
        if (double(u.down + u.up) >= cfg.capGiB * 1073741824. * .8 && lastAlertCycle != cycle()) {
            lastAlertCycle = cycle();
            notify(L"Data plan reminder",
                   L"You have used at least 80% of your configured data budget. Open Usage for details.");
        }
    }
    if (trayReady) {
        wstring tip = L"NetPulse\nDownload: " + np::speed(current.down, cfg.unit) + L"\nUpload: " +
                      np::speed(current.up, cfg.unit);
        if (cfg.bluetooth)
            tip += cfg.blueCaster ? L"\n" + bluetoothDetail() : L"\nBluetooth: " + bluetoothReading();
        wcsncpy_s(tray.szTip, tip.c_str(), _TRUNCATE);
        tray.uFlags = NIF_TIP;
        Shell_NotifyIconW(NIM_MODIFY, &tray);
    }
    if (IsWindowVisible(mainWindow) && !IsIconic(mainWindow))
        InvalidateRect(mainWindow, nullptr, FALSE);
    if (cfg.widget)
        renderWidget();
}
void drawGraph(Graphics &g, float x, float y, float w, float h, bool small = false) {
    auto t = theme();
    double now = GetTickCount64() / 1000.;
    double maxv = 125000.;
    for (auto &s : samples)
        if (now - s.time <= cfg.historySeconds)
            maxv = std::max(maxv, std::max(s.down, s.up) * 1.18);
    float left = small ? x : x + 74, top = y + 8, right = x + w - 8, bottom = y + h - (small ? 3 : 30);
    if (!small) {
        for (int i = 0; i <= 4; ++i) {
            float yy = top + (bottom - top) * i / 4;
            Pen p(t.border, 1);
            g.DrawLine(&p, left, yy, right, yy);
            text(g, np::speed(maxv * (4 - i) / 4, cfg.unit), x, yy - 10, 68, 20, 10, t.muted, false,
                 StringAlignmentFar);
        }
        text(g, L"−" + std::to_wstring(cfg.historySeconds) + L"s", left, bottom + 6, 80, 20, 11, t.muted);
        text(g, L"Now", right - 40, bottom + 6, 40, 20, 11, t.muted, false, StringAlignmentFar);
    }
    if (samples.size() < 2)
        return;
    for (int series = 0; series < 2; series++) {
        std::vector<PointF> pts;
        for (auto &s : samples) {
            if (now - s.time > cfg.historySeconds)
                continue;
            pts.emplace_back(left + float(1 - (now - s.time) / cfg.historySeconds) * (right - left),
                             bottom - float((series ? s.up : s.down) / maxv) * (bottom - top));
        }
        if (pts.size() < 2)
            continue;
        COLORREF c = series ? cfg.upload : cfg.download;
        if (!small) {
            std::vector<PointF> area = pts;
            area.insert(area.begin(), PointF(pts.front().X, bottom));
            area.push_back(PointF(pts.back().X, bottom));
            SolidBrush b(col(c, 20));
            g.FillPolygon(&b, area.data(), (INT)area.size());
        }
        Pen pen(col(c), small ? 1.4f : 2.f);
        pen.SetLineJoin(LineJoinRound);
        g.DrawLines(&pen, pts.data(), (INT)pts.size());
    }
}
void metric(Graphics &g, float x, float y, float w, const wchar_t *label, const wstring &value,
            const wstring &sub, Color accent) {
    auto t = theme();
    roundRect(g, x, y, w, 126, 12, t.card, t.border);
    roundRect(g, x + 18, y + 20, 4, 20, 2, accent);
    text(g, label, x + 32, y + 16, w - 48, 26, 11, t.muted, true);
    text(g, value, x + 20, y + 43, w - 32, 42, 29, t.fg, true);
    text(g, sub, x + 20, y + 91, w - 32, 19, 11, t.muted);
}
void drawTextPreview(Graphics &g, float x, float y, float width);
constexpr int textSizes[] = {10, 12, 14, 16, 20, 24};
constexpr COLORREF swatches[] = {RGB(255,255,255), RGB(59,211,178), RGB(112,194,255),
                                 RGB(189,163,255), RGB(255,204,102), RGB(255,134,154), RGB(19,24,35)};
void drawMain(Graphics &g, int width, int height) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.ScaleTransform(dpiScale, dpiScale);
    float w = width / dpiScale, h = height / dpiScale;
    auto t = theme();
    LinearGradientBrush ambient(PointF(0, 0), PointF(w, h), t.bg,
                                cfg.light ? Color(226, 239, 249) : Color(15, 33, 53));
    g.FillRectangle(&ambient, 0.f, 0.f, w, h);
    fill(g, 0, 0, 200, h, t.side);
    fill(g, 199, 0, 1, h, t.border);
    roundRect(g, 22, 27, 36, 36, 9, t.selected, t.accent);
    Pen pulse(t.accent, 2);
    PointF mark[] = {{27, 46}, {34, 46}, {39, 37}, {44, 53}, {48, 46}, {54, 46}};
    g.DrawLines(&pulse, mark, int(std::size(mark)));
    text(g, L"NetPulse", 70, 24, 125, 32, 21, t.fg, true);
    text(g, L"NETWORK MONITOR", 23, 78, 160, 24, 9, t.muted, true);
    text(g, L"NetPulse 2.1.1", 23, h - 50, 165, 22, 11, t.muted);
    float x = 232, cw = w - 264;
    const wchar_t *titles[] = {L"Live network", L"Data usage", L"Network adapters",
                               L"Settings", L"About NetPulse"};
    const wchar_t *subtitles[] = {L"Live throughput and usage from your selected network adapter.",
                                  L"Local history, session totals, and a budget you control.",
                                  L"Monitor the default route or select a specific network adapter.",
                                  L"Personalize the floating meter and the way NetPulse behaves.",
                                  L"A native Windows monitor with complete, editable source code."};
    text(g, titles[page], x, 23, cw - 110, 43, 26, t.fg, true);
    text(g, subtitles[page], x, 68, cw, 25, 12, t.muted);
    wstring state = paused ? L"PAUSED" : counterError ? L"UNAVAILABLE" : L"MONITORING";
    roundRect(g, w - 156, 34, 124, 27, 13, t.card, t.border);
    text(g, state, w - 149, 34, 110, 27, 9, paused ? t.muted : col(cfg.download), true,
         StringAlignmentCenter);
    if (page == 0) {
        float gap = 14, mw = (cw - gap * 2) / 3;
        auto day = usage.find(today());
        np::Usage du = day == usage.end() ? np::Usage{} : day->second;
        metric(g, x, 113, mw, L"DOWNLOAD", np::speed(current.down, cfg.unit),
               L"Peak  " + np::speed(peakDown, cfg.unit), col(cfg.download));
        metric(g, x + mw + gap, 113, mw, L"UPLOAD", np::speed(current.up, cfg.unit),
               L"Peak  " + np::speed(peakUp, cfg.unit), col(cfg.upload));
        metric(g, x + 2 * (mw + gap), 113, mw, L"USED TODAY", np::data(du.down + du.up),
               L"↓ " + np::data(du.down) + L"    ↑ " + np::data(du.up), t.accent);
        float gh = std::max(172.f, h - 442);
        roundRect(g, x, 255, cw, gh, 12, t.card, t.border);
        text(g, L"Network activity", x + 22, 267, cw - 260, 28, 15, t.fg, true);
        text(g, L"●  Download", x + cw - 220, 270, 108, 23, 11, col(cfg.download));
        text(g, L"●  Upload", x + cw - 108, 270, 90, 23, 11, col(cfg.upload));
        drawGraph(g, x + 18, 307, cw - 36, gh - 66);
        float yy = 255 + gh + 16;
        roundRect(g, x, yy, cw, 106, 12, t.card, t.border);
        text(g, L"ACTIVE CONNECTION", x + 22, yy + 12, cw - 220, 20, 10, t.muted, true);
        text(g, selectedLabel, x + 22, yy + 36, cw - 220, 26, 17, t.fg, true);
        wstring summary = cfg.bluetooth ? L"Bluetooth  " + bluetoothReading()
                                        : L"Session  ↓ " + np::data(sessionDown) + L"    ↑ " + np::data(sessionUp);
        text(g, summary, x + 22, yy + 72, cw - 240, 20, 11, t.muted);
    } else if (page == 1) {
        float mw = (cw - 28) / 3;
        auto u = totalSince(cycle());
        metric(g, x, 113, mw, L"THIS BILLING CYCLE", np::data(u.down + u.up), L"Since " + widen(cycle()),
               t.accent);
        metric(g, x + mw + 14, 113, mw, L"SESSION DOWNLOAD", np::data(sessionDown),
               L"While this app is running", col(cfg.download));
        metric(g, x + 2 * (mw + 14), 113, mw, L"SESSION UPLOAD", np::data(sessionUp),
               L"Across selected adapters", col(cfg.upload));
        roundRect(g, x, 255, cw, 90, 12, t.card, t.border);
        text(g, L"Monthly budget", x + 20, 263, 150, 26, 14, t.fg, true);
        wstring budget = cfg.capGiB > 0 ? std::to_wstring(int(cfg.capGiB)) + L" GiB budget  ·  Alert at 80%"
                                        : L"No data budget set";
        text(g, budget, x + 20, 290, cw - 210, 22, 11, t.muted);
        float ratio = cfg.capGiB > 0 ? std::min(1., double(u.down + u.up) / (cfg.capGiB * 1073741824.)) : 0;
        roundRect(g, x + 20, 323, cw - 40, 5, 2, t.border);
        if (ratio > 0)
            roundRect(g, x + 20, 323, (cw - 40) * ratio, 5, 2, t.accent);
        roundRect(g, x, 362, cw, h - 423, 12, t.card, t.border);
        text(g, L"Daily history", x + 20, 372, 200, 30, 15, t.fg, true);
        float ty = 414;
        text(g, L"DATE", x + 20, ty, 160, 22, 10, t.muted, true);
        text(g, L"DOWNLOAD", x + cw * .32f, ty, 150, 22, 10, t.muted, true);
        text(g, L"UPLOAD", x + cw * .57f, ty, 140, 22, 10, t.muted, true);
        text(g, L"TOTAL", x + cw * .80f, ty, 130, 22, 10, t.muted, true);
        int count = std::max(1, int((h - 490) / 34)), skip = 0, row = 0;
        for (auto it = usage.rbegin(); it != usage.rend() && row < count; ++it) {
            if (skip++ < historyOffset)
                continue;
            float yy = ty + 30 + row * 34;
            fill(g, x + 20, yy - 2, cw - 40, 1, t.border);
            text(g, widen(it->first), x + 20, yy, 160, 28, 12, t.fg);
            text(g, np::data(it->second.down), x + cw * .32f, yy, 140, 28, 12, col(cfg.download));
            text(g, np::data(it->second.up), x + cw * .57f, yy, 130, 28, 12, col(cfg.upload));
            text(g, np::data(it->second.down + it->second.up), x + cw * .80f, yy, 120, 28, 12, t.fg);
            row++;
        }
        if (usage.empty())
            text(g, L"Your first transfer will appear here. History is stored only on this PC.", x + 20, 452,
                 cw - 40, 40, 12, t.muted);
    } else if (page == 2) {
        roundRect(g, x, 113, cw, 95, 12, t.card, t.border);
        text(g, L"MONITORING SOURCE", x + 20, 122, 260, 22, 10, t.muted, true);
        text(g, L"Automatic follows the default route. Physical mode excludes virtual adapters.", x + 20, 176,
             cw - 40, 21, 11, t.muted);
        int maxRows = std::max(1, int((h - 289) / 102)), row = 0, skip = 0;
        for (auto &a : adapters) {
            if (skip++ < historyOffset)
                continue;
            if (row >= maxRows)
                break;
            float yy = 226 + row * 102;
            roundRect(g, x, yy, cw, 90, 10, t.card, t.border);
            text(g, a.name, x + 18, yy + 8, cw - 230, 26, 15, t.fg, true);
            text(g, a.up ? L"CONNECTED" : L"DISCONNECTED", x + cw - 156, yy + 9, 137, 24, 10,
                 a.up ? col(cfg.download) : t.muted, true, StringAlignmentFar);
            text(g, a.description, x + 18, yy + 34, cw - 36, 21, 11, t.muted);
            text(g,
                 (a.ip.empty() ? L"No IP address" : a.ip) + L"   ·   " +
                     (a.physical ? L"Physical" : L"Virtual") + L"   ·   Link " +
                     np::speed(double(a.link) / 8, np::AutoBits),
                 x + 18, yy + 59, cw - 36, 22, 11, t.muted);
            row++;
        }
        if (adapters.empty())
            text(g, L"No adapters available. Windows error: " + std::to_wstring(counterError), x, 230, cw, 40,
                 14, t.muted);
    } else if (page == 3) {
        float sy = 165, half = (cw - 18) / 2;
        roundRect(g, x, sy, half, h - sy - 67, 12, t.card, t.border);
        roundRect(g, x + half + 18, sy, half, h - sy - 67, 12, t.card, t.border);
        if (settingsTab == textTab) {
            float left = x + 20, right = x + half + 38, sw = half - 40;
            text(g, L"TYPOGRAPHY", left, sy + 13, sw, 24, 11, t.muted, true);
            text(g, L"Font family", left, sy + 46, sw, 22, 12, t.fg);
            text(g, L"Text size", left, sy + 110, sw, 22, 12, t.fg);
            text(g, L"8 – 72 px", left, sy + 110, sw, 22, 11, t.muted, false, StringAlignmentFar);
            text(g, L"Style", left, sy + 263, sw, 22, 12, t.fg);
            text(g, cfg.horizontal ? L"Space between readings" : L"Space between rows",
                 left, sy + 350, sw - 110, 26, 12, t.fg);
            text(g, L"LIVE PREVIEW", right, sy + 13, sw, 24, 11, t.muted, true);
            drawTextPreview(g, right, sy + 46, sw);
            text(g, L"Text color", right, sy + 178, sw - 122, 30, 12, t.fg);
            text(g, L"Text opacity", right, sy + 267, sw - 122, 26, 12, t.fg);
            text(g, L"Background opacity is under Frame & colors.", right, sy + 328, sw, 20, 11, t.muted);
            text(g, L"Use ↑ and ↓ in the size box for 1 px steps.", left, sy + 383, sw, 21, 11, t.muted);
        } else if (settingsTab == 0) {
            text(g, L"LAYOUT & UNITS", x + 20, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, cfg.font + L"   ·   " + std::to_wstring(cfg.fontSize) + L" px", x + 20, sy + 49,
                 half - 40, 22, 13, t.fg, true);
            text(g, L"Speed units", x + 20, sy + 151, half - 40, 22, 12, t.fg);
            text(g, L"Layout", x + 20, sy + 215, half - 40, 22, 12, t.fg);
            float rx = x + half + 38;
            text(g, L"METER BEHAVIOR", rx, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, L"Drag the meter to move it.", rx, sy + 220, half - 40, 22, 11, t.muted);
            if (renderedSize.cx > 0 && cfg.widget)
                text(g, L"On screen: " + std::to_wstring(renderedSize.cx) + L" × " +
                        std::to_wstring(renderedSize.cy) + L" px", rx, sy + 264, half - 40, 22, 12, t.accent);
        } else if (settingsTab == 2) {
            text(g, L"COLORS & BACKGROUND", x + 20, sy + 13, half - 40, 24, 11, t.muted, true);
            const wchar_t *labels[] = {L"Download arrow", L"Upload arrow", L"Background", L"Text",
                                       L"Border color"};
            for (int i = 0; i < 5; ++i)
                text(g, labels[i], x + 20, sy + 57 + 42 * i, half - 165, 28, 12, t.fg);
            text(g, L"Background opacity", x + 20, sy + 320, half - 165, 28, 12, t.fg);
            text(g, L"Background fades independently of the text.", x + 20, sy + 371, half - 40, 22, 11,
                 t.muted);
            float rx = x + half + 38;
            text(g, L"FRAME DIMENSIONS", rx, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, L"Border thickness", rx, sy + 50, half - 40, 22, 12, t.fg);
            text(g, L"Space around the text", rx, sy + 125, half - 40, 22, 12, t.fg);
            text(g, L"Width in pixels (0 = fit content)", rx, sy + 199, half - 40, 22, 12, t.fg);
            text(g, L"Height in pixels (0 = fit content)", rx, sy + 272, half - 40, 22, 12, t.fg);
            text(g, cfg.exactSize ? L"Small exact frames can clip text." : L"Change font size on the Text tab.",
                 rx, sy + 383, half - 40, 21, 10,
                 t.muted);
        } else if (settingsTab == 3) {
            text(g, L"BLUETOOTH AUDIO RATE", x + 20, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, cfg.blueCaster ? bluetoothStatus() : L"Sony WH-1000XM6", x + 20, sy + 49, half - 40, 36, 19, t.fg, true);
            text(g, bluetoothReading(), x + 20, sy + 89, half - 40, 52, 28, t.accent, true,
                 StringAlignmentNear, L"Consolas");
            text(g, bluetoothDetail(), x + 20, sy + 246, half - 40, 25, 11, t.fg);
            float rx = x + half + 38;
            if (cfg.blueCaster) {
                text(g, L"BLUECASTER", rx, sy + 13, half - 40, 24, 11, t.muted, true);
                text(g, L"BT shows media traffic including headers.", rx, sy + 108, half - 40, 28, 12, t.fg);
                text(g, L"LDAC shows the live encoder bitrate.", rx, sy + 140, half - 40, 28, 12, t.fg);
                text(g, L"Connect your headphones in BlueCaster.", rx, sy + 201, half - 40, 28, 12, t.muted);
                text(g, L"NetPulse reconnects automatically.", rx, sy + 231, half - 40, 28, 12, t.muted);
            } else {
                text(g, L"USBPCAP", rx, sy + 13, half - 40, 24, 11, t.muted, true);
                text(g, L"1. Install USBPcap and restart Windows.", rx, sy + 63, half - 40, 32, 12, t.fg);
                text(g, L"2. Start capture and approve if asked.", rx, sy + 101, half - 40, 32, 12, t.fg);
                text(g, L"3. Reconnect the headset, then play audio.", rx, sy + 139, half - 40, 32, 12, t.fg);
                text(g, L"Counts outbound Bluetooth ACL payload.", rx, sy + 212, half - 40, 25, 12, t.muted);
            }
        } else {
            text(g, L"MONITORING & STARTUP", x + 20, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, L"Refresh interval", x + 20, sy + 48, half - 40, 24, 12, t.fg);
            text(g, L"Graph time window", x + 20, sy + 116, half - 40, 24, 12, t.fg);
            text(g, L"DATA PLAN & APPEARANCE", x + half + 38, sy + 13, half - 40, 24, 11, t.muted, true);
            text(g, L"Monthly allowance (GiB, 0 = off)", x + half + 38, sy + 48, half - 40, 24, 12, t.fg);
            text(g, L"Billing reset day (1 to 28)", x + half + 38, sy + 116, half - 40, 24, 12, t.fg);
            text(g, L"Budget changes apply when you click Save budget.", x + half + 38, sy + 224, half - 40,
                 22, 10, t.muted);
            text(g, L"Startup is quiet. Desktop shortcuts open the app.", x + 20, sy + 320, half - 40, 21, 10,
                 t.muted);
            text(g, L"Keep the portable executable in a permanent folder.", x + 20, sy + 341, half - 40, 21,
                 10, t.muted);
        }
        const wchar_t *hint = settingsTab == textTab ? L"Text changes apply immediately and save automatically."
                                                    : L"Use the Text tab to adjust the size of the readings.";
        text(g, settingsFailed ? L"Could not save settings." : hint, x, h - 49, cw - 180, 30, 11,
             settingsFailed ? Color(255, 139, 132) : t.muted);
    } else {
        roundRect(g, x, 113, cw, 226, 12, t.card, t.border);
        text(g, L"NetPulse 2.1.1", x + 25, 132, cw - 50, 44, 30, t.fg, true);
        text(g, L"Live network and Bluetooth traffic", x + 25, 178, cw - 50, 28, 16, t.accent, true);
        text(g, L"Live network traffic, an adjustable desktop meter, and local usage history.", x + 25, 224,
             cw - 50, 25, 13, t.fg);
        text(g, L"No account. No ads. No telemetry. No background speed tests.", x + 25, 257, cw - 50, 25, 13,
             t.fg);
        text(g, L"Built with C++17 and the Windows API. Source included under the MIT license.", x + 25, 292,
             cw - 50, 25, 12, t.muted);
        roundRect(g, x, 357, cw, 178, 12, t.card, t.border);
        text(g, L"Know what is being measured", x + 23, 371, cw - 46, 30, 17, t.fg, true);
        text(g, L"Speeds reflect traffic through the selected adapter, including local network transfers.",
             x + 23, 415, cw - 46, 25, 12, t.muted);
        text(g, L"History covers only time NetPulse is open and monitoring. It is not an ISP bill.", x + 23,
             445, cw - 46, 25, 12, t.muted);
        text(g, L"VPN routing and multiple physical adapters can affect aggregate totals.", x + 23, 475,
             cw - 46, 25, 12, t.muted);
        text(g,
             L"Drag the meter to move it. Double-click it to open the dashboard. Right-click for controls.",
             x + 23, 505, cw - 46, 25, 12, t.muted);
    }
    if (page != 3) {
        bool saveFailed = settingsFailed || usageFailed;
        wstring foot = widgetError  ? L"Meter rendering error: " + std::to_wstring(widgetError)
                       : saveFailed ? L"Storage error: recent changes could not be saved."
                       : counterError
                           ? L"Windows network counters unavailable. Error " + std::to_wstring(counterError)
                       : paused ? L"Monitoring paused. Usage is not being recorded."
                                : L"●  Local monitoring   ·   " + selectedLabel + L"   ·   " +
                                      std::to_wstring(cfg.interval) + L" ms";
        text(g, foot, x, h - 40, cw, 25, 11, saveFailed ? Color(255, 139, 132) : t.muted);
    }
}

enum IDs {
    NAV = 100,
    PAUSE = 210,
    SHOW_WIDGET,
    OPEN_SETTINGS,
    EXPORT,
    OLDER,
    NEWER,
    ADAPTER_COMBO,
    REFRESH_ADAPTERS,
    TAB_WIDGET = 230,
    TAB_APP,
    EDIT_TEXT,
    FONT_FAMILY,
    UNIT,
    LAYOUT,
    COLOR_DOWN,
    COLOR_UP,
    COLOR_BG,
    COLOR_TEXT,
    OPACITY,
    TOGGLE_BOLD,
    TOGGLE_GRAPH,
    TOGGLE_TRANSPARENT,
    TOGGLE_TOP,
    TOGGLE_CLICK,
    TOGGLE_LOCK,
    INTERVAL,
    GRAPH_WINDOW,
    TOGGLE_STARTUP,
    TOGGLE_START_HIDDEN,
    TOGGLE_CLOSE,
    TOGGLE_THEME,
    CAP_EDIT,
    DAY_EDIT,
    SAVE_BUDGET,
    RESET_DEFAULTS,
    OPEN_FOLDER = 280,
    EXIT_APP,
    RESTORE_METER,
    RESUME_METER,
    RESET_SESSION,
    EXPORT_SETTINGS,
    IMPORT_SETTINGS,
    TAB_FRAME,
    BORDER_WIDTH,
    PADDING,
    FRAME_WIDTH,
    FRAME_HEIGHT,
    APPLY_FRAME,
    COLOR_BORDER,
    COMPACT_PRESET,
    TAB_BLUETOOTH,
    TOGGLE_BLUETOOTH,
    START_BLUETOOTH,
    USBPCAP_HELP,
    USE_BLUECASTER,
    SHOW_ENCODER,
    TOGGLE_EXACT,
    FONT_PIXELS,
    TEXT_OPACITY,
    DIGITAL_PRESET,
    TAB_TEXT,
    FONT_SMALLER,
    FONT_LARGER,
    TOGGLE_ITALIC,
    TOGGLE_UNDERLINE,
    TOGGLE_SHADOW,
    FIELD_GAP,
    FIT_TEXT,
    SIZE_SLIDER,
    ALPHA_SLIDER,
    FONT_PRESET = 320,
    SWATCH = 330
};
void rebuildControls();
void applyWidget(bool place);
void command(int id, int notification = 0);
void bringMain() {
    if (!mainWindow)
        return;
    RECT bounds{}, anchor{};
    GetWindowRect(mainWindow, &bounds);
    if (!MonitorFromRect(&bounds, MONITOR_DEFAULTTONULL) &&
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &anchor, 0))
        SetWindowPos(mainWindow, nullptr, anchor.left + 24, anchor.top + 24, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(mainWindow, SW_RESTORE);
    SetForegroundWindow(mainWindow);
}
void destroyControls() {
    for (auto c : controls)
        DestroyWindow(c.hwnd);
    controls.clear();
}
HWND control(int id, const wchar_t *cls, const wstring &label, float x, float y, float w, float h,
             DWORD style) {
    HWND c = CreateWindowExW(0, cls, label.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, px(x), px(y),
                             px(w), px(h), mainWindow, (HMENU)(INT_PTR)id, instance, nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)uiFont, TRUE);
    if (wcscmp(cls, L"BUTTON") == 0)
        SetWindowTheme(c, L"", L"");
    if (wcscmp(cls, L"COMBOBOX") == 0)
        SetWindowTheme(c, cfg.light ? L"Explorer" : L"DarkMode_Explorer", nullptr);
    controls.push_back({c, id});
    return c;
}
void button(int id, const wstring &label, float x, float y, float w, float h = 34) {
    control(id, L"BUTTON", label, x, y, w, h, BS_OWNERDRAW);
}
void combo(int id, const std::vector<wstring> &options, int index, float x, float y, float w) {
    HWND c = control(id, L"COMBOBOX", L"", x, y, w, 250,
                     CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL);
    SendMessageW(c, CB_SETITEMHEIGHT, -1, px(21));
    SendMessageW(c, CB_SETITEMHEIGHT, 0, px(23));
    for (auto &s : options)
        SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)s.c_str());
    SendMessageW(c, CB_SETCURSEL, std::max(0, index), 0);
}
void slider(int id, const wchar_t *label, int low, int high, int value, float x, float y, float width) {
    HWND track = control(id, TRACKBAR_CLASSW, label, x, y, width, 27, TBS_HORZ | TBS_NOTICKS | TBS_BOTH);
    SendMessageW(track, TBM_SETRANGE, FALSE, MAKELPARAM(low, high));
    SendMessageW(track, TBM_SETPOS, TRUE, value);
    SendMessageW(track, TBM_SETPAGESIZE, 0, 5);
}
void toggle(int id, const wchar_t *label, bool value, float x, float y, float w) {
    button(id, wstring(value ? L"●  " : L"○  ") + label + (value ? L"    On" : L"    Off"), x, y, w, 31);
}
// Enumerate installed scalable fonts once, when the text editor first opens.
const std::vector<wstring> &meterFonts() {
    static const auto fonts = [] {
        std::vector<wstring> result;
        InstalledFontCollection installed;
        int count = installed.GetFamilyCount(), found = 0;
        if (count > 0) {
            std::vector<FontFamily> families(count);
            installed.GetFamilies(count, families.data(), &found);
            for (int i = 0; i < found; ++i) {
                wchar_t name[LF_FACESIZE]{};
                if (families[i].GetFamilyName(name) == Ok && name[0] && name[0] != L'@' &&
                    families[i].IsStyleAvailable(FontStyleRegular))
                    result.emplace_back(name);
            }
        }
        if (result.empty()) result.emplace_back(L"Segoe UI");
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }();
    return fonts;
}
void rebuildControls() {
    if (rebuildingControls || !mainWindow)
        return;
    rebuildingControls = true;
    HWND focused = GetFocus();
    int focusID = focused ? GetDlgCtrlID(focused) : 0;
    destroyControls();
    RECT rc;
    GetClientRect(mainWindow, &rc);
    updateLayoutSize(rc);
    if (editBrush) DeleteObject(editBrush);
    editBrush = CreateSolidBrush(cfg.light ? RGB(250, 252, 255) : RGB(23, 40, 56));
    if (uiFont) DeleteObject(uiFont);
    uiFont = CreateFontW(-px(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    float h = layoutHeight, x = 232, cw = layoutWidth - 264;
    const wchar_t *nav[] = {L"◈   Dashboard", L"▤   Data usage", L"⇄   Adapters", L"⚙   Customize",
                            L"ⓘ   About"};
    for (int i = 0; i < 5; i++)
        button(NAV + i, nav[i], 13, 122 + i * 49, 174, 40);
    if (page == 0) {
        float yy = 255 + std::max(172.f, h - 442) + 16;
        button(PAUSE, paused ? L"Resume monitoring" : L"Pause monitoring", x + cw - 197, yy + 18, 176);
        button(SHOW_WIDGET, cfg.widget ? L"Hide floating meter" : L"Show floating meter", x + cw - 197,
               yy + 59, 176);
    }
    if (page == 1) {
        button(OPEN_SETTINGS, L"Set budget", x + cw - 164, 274, 143);
        button(EXPORT, L"Export CSV", x + cw - 146, 372, 127);
        button(OLDER, L"Older", x + cw - 310, 372, 71);
        button(NEWER, L"Newer", x + cw - 231, 372, 76);
    }
    if (page == 2) {
        std::vector<wstring> labels = {L"Automatic • Default route", L"All physical adapters"};
        comboAdapters = {L"auto", L"physical"};
        int selected = 0;
        for (auto &a : adapters) {
            labels.push_back(a.name + (a.up ? L"" : L" (disconnected)"));
            comboAdapters.push_back(a.id);
        }
        auto it = std::find(comboAdapters.begin(), comboAdapters.end(), cfg.adapter);
        if (it != comboAdapters.end())
            selected = (int)(it - comboAdapters.begin());
        else {
            labels.push_back(L"Saved adapter (unavailable)");
            comboAdapters.push_back(cfg.adapter);
            selected = (int)labels.size() - 1;
        }
        combo(ADAPTER_COMBO, labels, selected, x + 20, 147, cw - 180);
        button(REFRESH_ADAPTERS, L"Refresh", x + cw - 140, 142, 120);
        button(OLDER, L"Next", x + cw - 90, h - 81, 90);
        button(NEWER, L"Previous", x + cw - 194, h - 81, 96);
    }
    if (page == 3) {
        float tab = (cw - 40) / 5;
        button(TAB_TEXT, L"Text", x, 113, tab, 36);
        button(TAB_WIDGET, L"Meter & units", x + tab + 10, 113, tab, 36);
        button(TAB_FRAME, L"Frame & colors", x + 2 * (tab + 10), 113, tab, 36);
        button(TAB_BLUETOOTH, L"Bluetooth", x + 3 * (tab + 10), 113, tab, 36);
        button(TAB_APP, L"Startup & app", x + 4 * (tab + 10), 113, tab, 36);
        button(RESET_DEFAULTS, L"Reset appearance", x + cw - 158, h - 49, 158, 30);
        float sy = 165, half = (cw - 18) / 2, left = x + 20, right = x + half + 38, sw = half - 40;
        if (settingsTab == textTab) {
            const auto &fonts = meterFonts();
            auto selected = std::find(fonts.begin(), fonts.end(), cfg.font);
            combo(FONT_FAMILY, fonts, int(selected - fonts.begin()), left, sy + 73, sw);
            if (selected == fonts.end()) {
                HWND box = GetDlgItem(mainWindow, FONT_FAMILY);
                auto index = SendMessageW(box, CB_ADDSTRING, 0, (LPARAM)cfg.font.c_str());
                SendMessageW(box, CB_SETCURSEL, index, 0);
            }
            button(FONT_SMALLER, L"−", left, sy + 139, 48, 35);
            control(FONT_PIXELS, L"EDIT", std::to_wstring(cfg.fontSize), left + 56, sy + 146,
                    sw - 112, 22, WS_BORDER | ES_CENTER | ES_NUMBER | ES_AUTOHSCROLL);
            SendDlgItemMessageW(mainWindow, FONT_PIXELS, EM_SETLIMITTEXT, 2, 0);
            button(FONT_LARGER, L"+", left + sw - 48, sy + 139, 48, 35);
            slider(SIZE_SLIDER, L"Text size in pixels", MIN_FONT, MAX_FONT, cfg.fontSize, left, sy + 182, sw);
            float step = (sw + 6) / std::size(textSizes);
            for (int i = 0; i < int(std::size(textSizes)); ++i)
                button(FONT_PRESET + i, std::to_wstring(textSizes[i]), left + step * i, sy + 219, step - 6, 30);
            float style = (sw + 6) / 4;
            button(TOGGLE_BOLD, L"Bold", left, sy + 290, style - 6, 34);
            button(TOGGLE_ITALIC, L"Italic", left + style, sy + 290, style - 6, 34);
            button(TOGGLE_UNDERLINE, L"Underline", left + style * 2, sy + 290, style - 6, 34);
            button(TOGGLE_SHADOW, L"Shadow", left + style * 3, sy + 290, style - 6, 34);
            std::vector<wstring> gaps, opacity;
            for (int n = 0; n <= 32; ++n) gaps.push_back(std::to_wstring(n) + L" px");
            for (int n = 10; n <= 100; ++n) opacity.push_back(std::to_wstring(n) + L"%");
            combo(FIELD_GAP, gaps, cfg.horizontal ? cfg.columnGap : cfg.rowGap, left + sw - 104, sy + 352, 104);
            button(COLOR_TEXT, hexColor(cfg.text), right + sw - 114, sy + 178, 114, 30);
            float chip = (sw + 8) / std::size(swatches);
            for (int i = 0; i < int(std::size(swatches)); ++i)
                button(SWATCH + i, hexColor(swatches[i]), right + chip * i, sy + 219, chip - 8, 31);
            combo(TEXT_OPACITY, opacity, cfg.textOpacity - 10, right + sw - 114, sy + 269, 114);
            slider(ALPHA_SLIDER, L"Text opacity in percent", 10, 100, cfg.textOpacity, right, sy + 298, sw);
            button(FIT_TEXT, L"Fit bar to text", right, sy + 366, (sw - 10) / 2, 34);
            button(SHOW_WIDGET, cfg.widget ? L"Hide meter" : L"Show meter", right + (sw + 10) / 2,
                   sy + 366, (sw - 10) / 2, 34);
        } else if (settingsTab == 0) {
            button(EDIT_TEXT, L"Edit text size, font and color", left, sy + 83, sw);
            auto chosen = std::find(unitChoices.begin(), unitChoices.end(), cfg.unit);
            combo(UNIT,
                  {L"Auto bytes: B/s → KB/s → MB/s → GB/s", L"B/s (bytes per second)", L"KB/s", L"MB/s",
                   L"GB/s", L"Auto bits: bps → Kbps → Mbps", L"Kbps", L"Mbps", L"Gbps", L"KiB/s (1024 bytes)",
                   L"MiB/s (1024 KiB)"},
                  int(chosen - unitChoices.begin()), left, sy + 179, sw);
            combo(LAYOUT, {L"Stacked", L"Horizontal"}, cfg.horizontal ? 1 : 0, left,
                  sy + 241, sw);
            toggle(SHOW_WIDGET, L"Show floating meter", cfg.widget, left, sy + 297, sw);
            button(COMPACT_PRESET, L"Use compact, text-only meter", left, sy + 349, sw);
            toggle(TOGGLE_GRAPH, L"Mini activity graph", cfg.miniGraph, right, sy + 56, sw);
            toggle(TOGGLE_TOP, L"Always on top", cfg.topmost, right, sy + 98, sw);
            toggle(TOGGLE_LOCK, L"Lock meter position", cfg.locked, right, sy + 140, sw);
            toggle(TOGGLE_CLICK, L"Click through meter", cfg.clickThrough, right, sy + 182, sw);
            toggle(TOGGLE_STARTUP, L"Start with Windows", startupEnabled(), right, sy + 307, sw);
            button(DIGITAL_PRESET, L"Use classic rectangular bar", right, sy + 349, sw, 34);
        } else if (settingsTab == 2) {
            button(COLOR_DOWN, hexColor(cfg.download), left + sw - 110, sy + 56, 110, 30);
            button(COLOR_UP, hexColor(cfg.upload), left + sw - 110, sy + 98, 110, 30);
            button(COLOR_BG, hexColor(cfg.background), left + sw - 110, sy + 140, 110, 30);
            button(COLOR_TEXT, hexColor(cfg.text), left + sw - 110, sy + 182, 110, 30);
            button(COLOR_BORDER, hexColor(cfg.borderColor), left + sw - 110, sy + 224, 110, 30);
            toggle(TOGGLE_TRANSPARENT, L"Show background", !cfg.transparent, left, sy + 274, sw);
            std::vector<wstring> opacity;
            for (int i = 0; i <= 100; ++i)
                opacity.push_back(std::to_wstring(i) + L"%");
            combo(OPACITY, opacity, cfg.backgroundOpacity, left + sw - 110, sy + 321, 110);
            std::vector<wstring> borders, spaces;
            for (int i = 0; i <= 8; ++i)
                borders.push_back(i ? std::to_wstring(i) + L" px" : L"None (0 px)");
            for (int i = 0; i <= 24; ++i)
                spaces.push_back(std::to_wstring(i) + L" px");
            combo(BORDER_WIDTH, borders, cfg.borderWidth, right, sy + 80, sw);
            combo(PADDING, spaces, cfg.padding, right, sy + 155, sw);
            control(FRAME_WIDTH, L"EDIT", std::to_wstring(cfg.frameWidth), right, sy + 230, sw, 29,
                    WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL);
            control(FRAME_HEIGHT, L"EDIT", std::to_wstring(cfg.frameHeight), right, sy + 302, sw, 29,
                    WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL);
            SendDlgItemMessageW(mainWindow, FRAME_WIDTH, EM_SETLIMITTEXT, 4, 0);
            SendDlgItemMessageW(mainWindow, FRAME_HEIGHT, EM_SETLIMITTEXT, 3, 0);
            toggle(TOGGLE_EXACT, L"Exact dimensions", cfg.exactSize, right, sy + 338, sw * .55f);
            button(APPLY_FRAME, L"Apply size", right + sw * .55f + 8, sy + 338, sw * .45f - 8, 31);
        } else if (settingsTab == 3) {
            toggle(TOGGLE_BLUETOOTH, L"Show Bluetooth rate", cfg.bluetooth, left, sy + 150, sw);
            toggle(USE_BLUECASTER, L"Use BlueCaster", cfg.blueCaster, left, sy + 195, sw);
            if (cfg.blueCaster)
                toggle(SHOW_ENCODER, L"Show LDAC bitrate on meter", cfg.encoderRate, right, sy + 55, sw);
            else {
                button(START_BLUETOOTH, L"Start Bluetooth capture", left, sy + 285, sw);
                button(USBPCAP_HELP, L"Get USBPcap", right, sy + 285, sw);
            }
        } else {
            combo(INTERVAL,
                  {L"250 ms • responsive", L"500 ms", L"1000 ms • balanced", L"2000 ms",
                   L"3000 ms • low overhead"},
                  cfg.interval <= 250    ? 0
                  : cfg.interval <= 500  ? 1
                  : cfg.interval <= 1000 ? 2
                  : cfg.interval <= 2000 ? 3
                                         : 4,
                  left, sy + 78, sw);
            combo(GRAPH_WINDOW, {L"30 seconds", L"60 seconds", L"120 seconds", L"300 seconds"},
                  cfg.historySeconds <= 30    ? 0
                  : cfg.historySeconds <= 60  ? 1
                  : cfg.historySeconds <= 120 ? 2
                                              : 3,
                  left, sy + 146, sw);
            toggle(TOGGLE_STARTUP, L"Start with Windows", startupEnabled(), left, sy + 199, sw);
            toggle(TOGGLE_START_HIDDEN, L"Manual launch: meter only", cfg.startHidden, left, sy + 237, sw);
            toggle(TOGGLE_CLOSE, L"Close button hides to tray", cfg.closeToTray, left, sy + 275, sw);
            control(CAP_EDIT, L"EDIT", std::to_wstring(int(cfg.capGiB)), right, sy + 78, sw, 29,
                    WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL);
            SendDlgItemMessageW(mainWindow, CAP_EDIT, EM_SETLIMITTEXT, 6, 0);
            control(DAY_EDIT, L"EDIT", std::to_wstring(cfg.resetDay), right, sy + 146, sw, 29,
                    WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL);
            SendDlgItemMessageW(mainWindow, DAY_EDIT, EM_SETLIMITTEXT, 2, 0);
            button(SAVE_BUDGET, L"Save budget", right, sy + 189, sw);
            toggle(TOGGLE_THEME, L"Light theme", cfg.light, right, sy + 264, sw);
            button(EXPORT_SETTINGS, L"Export settings", right, sy + 309, (sw - 8) / 2);
            button(IMPORT_SETTINGS, L"Import settings", right + (sw + 8) / 2, sy + 309, (sw - 8) / 2);
            button(RESTORE_METER, L"Reset meter position", right, sy + 354, sw);
        }
    }
    if (page == 4) {
        button(OPEN_FOLDER, L"Open data folder", x, h - 77, 158);
        button(RESET_SESSION, L"Reset session", x + 169, h - 77, 144);
        button(EXIT_APP, L"Quit NetPulse", x + 324, h - 77, 144);
    }
    InvalidateRect(mainWindow, nullptr, FALSE);
    if (focusID) {
        HWND c = GetDlgItem(mainWindow, focusID);
        if (c)
            SetFocus(c);
    }
    rebuildingControls = false;
}
// The native trackbar handles keyboard input, mouse capture and accessibility.
LRESULT drawSlider(NMCUSTOMDRAW *draw) {
    if (draw->dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    HWND track = draw->hdr.hwndFrom;
    RECT bounds{}, thumb{};
    GetClientRect(track, &bounds);
    SendMessageW(track, TBM_GETTHUMBRECT, 0, (LPARAM)&thumb);
    float width = bounds.right / dpiScale, middle = bounds.bottom / (2 * dpiScale);
    float center = (thumb.left + thumb.right) / (2 * dpiScale);
    center = std::clamp(center, 7.f, width - 7.f);
    Graphics g(draw->hdc);
    auto t = theme();
    g.Clear(t.card);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.ScaleTransform(dpiScale, dpiScale);
    roundRect(g, 6, middle - 2, width - 12, 4, 2, t.border);
    roundRect(g, 6, middle - 2, center - 6, 4, 2, t.accent);
    if (GetFocus() == track)
        roundRect(g, center - 7, middle - 9, 14, 18, 7, t.selected, t.accent);
    roundRect(g, center - 6, middle - 6, 12, 12, 6, t.accent);
    return CDRF_SKIPDEFAULT;
}
void drawChoice(DRAWITEMSTRUCT *d) {
    if (d->itemID == UINT(-1)) return;
    const auto &r = d->rcItem;
    LRESULT len = SendMessageW(d->hwndItem, CB_GETLBTEXTLEN, d->itemID, 0);
    if (len < 0) return;
    wstring title(size_t(len) + 1, L'\0');
    SendMessageW(d->hwndItem, CB_GETLBTEXT, d->itemID, (LPARAM)title.data());
    title.resize(size_t(len));
    auto t = theme();
    bool selected = (d->itemState & ODS_SELECTED) != 0;
    Graphics g(d->hDC);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.ScaleTransform(dpiScale, dpiScale);
    float x = r.left / dpiScale, y = r.top / dpiScale;
    float w = (r.right - r.left) / dpiScale, h = (r.bottom - r.top) / dpiScale;
    fill(g, x, y, w, h, selected ? t.selected : t.card);
    text(g, title, x + 6, y, w - 10, h, 12, selected ? t.accent : t.fg);
}
void drawButton(DRAWITEMSTRUCT *d) {
    Graphics g(d->hDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.ScaleTransform(dpiScale, dpiScale);
    auto t = theme();
    float w = (d->rcItem.right - d->rcItem.left) / dpiScale,
          h = (d->rcItem.bottom - d->rcItem.top) / dpiScale;
    bool nav = d->CtlID >= NAV && d->CtlID < NAV + 5,
         selected = nav ? (d->CtlID - NAV == UINT(page))
                        : (d->CtlID == TAB_TEXT && settingsTab == textTab) ||
                              (d->CtlID == TOGGLE_BOLD && cfg.bold) ||
                              (d->CtlID == TOGGLE_ITALIC && cfg.italic) ||
                              (d->CtlID == TOGGLE_UNDERLINE && cfg.underline) ||
                              (d->CtlID == TOGGLE_SHADOW && cfg.shadow) ||
                              (d->CtlID >= FONT_PRESET && d->CtlID < FONT_PRESET + std::size(textSizes) &&
                               cfg.fontSize == textSizes[d->CtlID - FONT_PRESET]) ||
                              (d->CtlID == TAB_WIDGET && settingsTab == 0) ||
                              (d->CtlID == TAB_APP && settingsTab == 1) ||
                              (d->CtlID == TAB_FRAME && settingsTab == 2) ||
                              (d->CtlID == TAB_BLUETOOTH && settingsTab == 3);
    bool tab = d->CtlID == TAB_TEXT || d->CtlID == TAB_WIDGET || d->CtlID == TAB_FRAME ||
               d->CtlID == TAB_BLUETOOTH || d->CtlID == TAB_APP;
    g.Clear(nav ? t.side : page == 3 && !tab && d->CtlID != RESET_DEFAULTS ? t.card : t.bg);
    roundRect(g, 0, 0, w - 1, h - 1, 7,
              selected                        ? t.selected
              : (d->itemState & ODS_SELECTED) ? t.border
              : nav                           ? t.side
                                              : t.card,
              nav ? Color(0, 0, 0, 0) : selected ? t.accent : t.border);
    wchar_t label[260];
    GetWindowTextW(d->hwndItem, label, 260);
    Color fg = selected ? t.accent : t.fg;
    if (d->CtlID >= SWATCH && d->CtlID < SWATCH + std::size(swatches)) {
        COLORREF color = swatches[d->CtlID - SWATCH];
        if (color == cfg.text)
            roundRect(g, 1, 1, w - 3, h - 3, 6, t.accent);
        roundRect(g, 4, 4, w - 9, h - 9, 4, col(color), t.border);
    } else if (d->CtlID == FONT_SMALLER || d->CtlID == FONT_LARGER) {
        text(g, label, 0, 0, w, h, 19, t.accent, true, StringAlignmentCenter);
    } else if ((d->CtlID >= COLOR_DOWN && d->CtlID <= COLOR_TEXT) || d->CtlID == COLOR_BORDER) {
        COLORREF colors[] = {cfg.download, cfg.upload, cfg.background, cfg.text};
        fg = col(d->CtlID == COLOR_BORDER ? cfg.borderColor : colors[d->CtlID - COLOR_DOWN]);
        roundRect(g, 9, 9, 12, 12, 3, fg, t.border);
        fg = t.fg;
        text(g, label, 27, 0, w - 30, h, 11, fg);
    } else
        text(g, label, nav ? 15 : 8, 0, w - (nav ? 22 : 16), h, nav ? 13 : 11, fg, selected,
             nav ? StringAlignmentNear : StringAlignmentCenter);
    if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
        Pen p(t.accent);
        g.DrawRectangle(&p, 3.f, 3.f, w - 7, h - 7);
    }
}
void chooseColor(COLORREF &color) {
    CHOOSECOLORW cc{};
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = mainWindow;
    cc.rgbResult = color;
    cc.lpCustColors = customColors;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc))
        color = cc.rgbResult;
}
bool fileDialog(wstring &file, bool save, const wchar_t *filter, const wchar_t *ext, const wchar_t *initial) {
    wchar_t path[32768];
    wcsncpy_s(path, initial, _TRUNCATE);
    OPENFILENAMEW o{};
    o.lStructSize = sizeof(o);
    o.hwndOwner = mainWindow;
    o.lpstrFilter = filter;
    o.lpstrFile = path;
    o.nMaxFile = 32768;
    o.lpstrDefExt = ext;
    o.Flags =
        OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) {
        file = path;
        return true;
    }
    return false;
}
void exportUsage() {
    wstring path;
    if (fileDialog(path, true, L"CSV file (*.csv)\0*.csv\0\0", L"csv", L"NetPulse-usage.csv")) {
        auto csv = np::usageCSV(usage);
        if (!writeAtomic(path, csv.data(), csv.size()))
            MessageBoxW(mainWindow, L"The CSV could not be saved.", APP, MB_ICONERROR);
        else
            MessageBoxW(mainWindow, L"Your usage history has been exported.", APP, MB_ICONINFORMATION);
    }
}
void resetBaselines() {
    sampler.reset();
    lastTick = 0;
    current = {};
    samples.clear();
}
void updateTextSize(int size, bool typing = false, bool dragging = false) {
    const int next = std::clamp(size, MIN_FONT, MAX_FONT);
    if (cfg.fontSize != next) {
        cfg.fontSize = next;
        if (!dragging)
            SendDlgItemMessageW(mainWindow, SIZE_SLIDER, TBM_SETPOS, TRUE, next);
        renderWidget();
        if (!dragging) saveSettings();
        InvalidateRect(mainWindow, nullptr, FALSE);
        for (int i = 0; i < int(std::size(textSizes)); ++i)
            if (HWND button = GetDlgItem(mainWindow, FONT_PRESET + i))
                InvalidateRect(button, nullptr, FALSE);
    }
    // Preserve the caret and partially typed digits. Never rebuild the editor on EN_CHANGE.
    if (!typing && GetDlgItem(mainWindow, FONT_PIXELS))
        SetDlgItemInt(mainWindow, FONT_PIXELS, cfg.fontSize, FALSE);
}
void editTextSize(bool commit) {
    BOOL valid = FALSE;
    UINT value = GetDlgItemInt(mainWindow, FONT_PIXELS, &valid, FALSE);
    if (valid && value >= MIN_FONT && value <= MAX_FONT)
        updateTextSize(int(value), !commit);
    else if (commit)
        updateTextSize(valid ? int(value) : cfg.fontSize);
}
void scrollText(int id, HWND track, int reason) {
    if (rebuildingControls || (id != SIZE_SLIDER && id != ALPHA_SLIDER)) return;
    int value = int(SendMessageW(track, TBM_GETPOS, 0, 0));
    bool dragging = reason == TB_THUMBTRACK;
    if (id == SIZE_SLIDER) {
        updateTextSize(value, false, dragging);
    } else if (cfg.textOpacity != value) {
        cfg.textOpacity = std::clamp(value, 10, 100);
        SendDlgItemMessageW(mainWindow, TEXT_OPACITY, CB_SETCURSEL, cfg.textOpacity - 10, 0);
        renderWidget();
        InvalidateRect(mainWindow, nullptr, FALSE);
        if (!dragging) saveSettings();
    }
    // Avoid synchronous settings writes on every pixel of a mouse drag.
    if (reason == TB_ENDTRACK) {
        saveSettings();
        InvalidateRect(mainWindow, nullptr, FALSE);
    }
}
void command(int id, int notification) {
    if (rebuildingControls)
        return;
    if (id >= NAV && id < NAV + 5) {
        page = id - NAV;
        if (page == 2) refreshDetails();
        if (page == 3) settingsTab = textTab;
        historyOffset = 0;
        rebuildControls();
        return;
    }
    auto selection = [&](int n) { return int(SendDlgItemMessageW(mainWindow, n, CB_GETCURSEL, 0, 0)); };
    if (id == FONT_PIXELS) {
        if (notification == EN_CHANGE || notification == EN_KILLFOCUS)
            editTextSize(notification == EN_KILLFOCUS);
        return;
    }
    if (id == FONT_SMALLER || id == FONT_LARGER) {
        updateTextSize(cfg.fontSize + (id == FONT_LARGER ? 1 : -1));
        return;
    }
    if (id >= FONT_PRESET && id < FONT_PRESET + int(std::size(textSizes))) {
        updateTextSize(textSizes[id - FONT_PRESET]);
        return;
    }
    if (id == CAP_EDIT || id == DAY_EDIT || id == FRAME_WIDTH || id == FRAME_HEIGHT)
        return;
    bool fromPalette = id >= SWATCH && id < SWATCH + int(std::size(swatches));
    if (fromPalette) {
        cfg.text = swatches[id - SWATCH];
        id = COLOR_TEXT;
    }
    switch (id) {
    case PAUSE:
        paused = !paused;
        resetBaselines();
        break;
    case SHOW_WIDGET:
        cfg.widget = !cfg.widget;
        break;
    case OPEN_SETTINGS:
        page = 3;
        settingsTab = 1;
        break;
    case TAB_TEXT:
    case EDIT_TEXT:
        settingsTab = textTab;
        break;
    case TAB_WIDGET:
        settingsTab = 0;
        break;
    case TAB_FRAME:
        settingsTab = 2;
        break;
    case TAB_APP:
        settingsTab = 1;
        break;
    case TAB_BLUETOOTH:
        settingsTab = 3;
        break;
    case TOGGLE_BLUETOOTH:
        cfg.bluetooth = !cfg.bluetooth;
        enableMeter(true);
        sampleBluetooth(GetTickCount64());
        break;
    case USE_BLUECASTER:
        cfg.blueCaster = !cfg.blueCaster;
        enableMeter(false);
        sampleBluetooth(GetTickCount64());
        break;
    case SHOW_ENCODER:
        cfg.encoderRate = !cfg.encoderRate;
        sampleBluetooth(GetTickCount64());
        break;
    case START_BLUETOOTH:
        cfg.bluetooth = true;
        bluetoothMeter.start();
        sampleBluetooth(GetTickCount64());
        break;
    case USBPCAP_HELP:
        ShellExecuteW(mainWindow, L"open", L"https://desowin.org/usbpcap/", nullptr, nullptr, SW_SHOWNORMAL);
        return;
    case EXPORT:
        exportUsage();
        return;
    case OLDER:
        historyOffset =
            std::min(historyOffset + 1, std::max(0, int(page == 1 ? usage.size() : adapters.size()) - 1));
        break;
    case NEWER:
        historyOffset = std::max(0, historyOffset - 1);
        break;
    case REFRESH_ADAPTERS:
        refreshDetails();
        break;
    case ADAPTER_COMBO:
        if (notification != CBN_SELCHANGE)
            return;
        {
            int i = selection(id);
            if (i >= 0 && i < int(comboAdapters.size()))
                cfg.adapter = comboAdapters[i];
            resetBaselines();
        }
        break;
    case FONT_FAMILY: {
        if (notification != CBN_SELCHANGE) return;
        int i = selection(id);
        const auto &fonts = meterFonts();
        if (i < 0 || i >= int(fonts.size())) return;
        cfg.font = fonts[i];
        break;
    }
    case TEXT_OPACITY:
        if (notification != CBN_SELCHANGE) return;
        cfg.textOpacity = std::clamp(selection(id) + 10, 10, 100);
        SendDlgItemMessageW(mainWindow, ALPHA_SLIDER, TBM_SETPOS, TRUE, cfg.textOpacity);
        break;
    case FIELD_GAP:
        if (notification != CBN_SELCHANGE) return;
        (cfg.horizontal ? cfg.columnGap : cfg.rowGap) = std::clamp(selection(id), 0, 32);
        break;
    case TOGGLE_ITALIC:
        cfg.italic = !cfg.italic;
        break;
    case TOGGLE_UNDERLINE:
        cfg.underline = !cfg.underline;
        break;
    case TOGGLE_SHADOW:
        cfg.shadow = !cfg.shadow;
        break;
    case FIT_TEXT:
        cfg.frameWidth = cfg.frameHeight = 0;
        cfg.exactSize = false;
        break;
    case UNIT:
        if (notification != CBN_SELCHANGE)
            return;
        cfg.unit = unitChoices[std::clamp(selection(id), 0, int(unitChoices.size()) - 1)];
        break;
    case LAYOUT:
        if (notification != CBN_SELCHANGE)
            return;
        cfg.horizontal = selection(id) == 1;
        break;
    case OPACITY:
        if (notification != CBN_SELCHANGE)
            return;
        cfg.backgroundOpacity = std::clamp(selection(id), 0, 100);
        break;
    case BORDER_WIDTH:
        if (notification != CBN_SELCHANGE)
            return;
        cfg.borderWidth = std::clamp(selection(id), 0, 8);
        break;
    case PADDING:
        if (notification != CBN_SELCHANGE)
            return;
        cfg.padding = std::clamp(selection(id), 0, 24);
        break;
    case COLOR_BORDER:
        chooseColor(cfg.borderColor);
        break;
    case TOGGLE_EXACT:
    case APPLY_FRAME: {
        BOOL widthOK = FALSE, heightOK = FALSE;
        UINT width = GetDlgItemInt(mainWindow, FRAME_WIDTH, &widthOK, FALSE);
        UINT height = GetDlgItemInt(mainWindow, FRAME_HEIGHT, &heightOK, FALSE);
        if (!widthOK || !heightOK || width > MAX_FRAME_WIDTH || height > MAX_FRAME_HEIGHT) {
            MessageBoxW(mainWindow,
                        L"Width: 0 to 1400 pixels. Height: 0 to 600 pixels. Use 0 for automatic sizing.", APP,
                        MB_ICONWARNING);
            return;
        }
        cfg.frameWidth = width;
        cfg.frameHeight = height;
        if (id == TOGGLE_EXACT)
            cfg.exactSize = !cfg.exactSize;
        break;
    }
    case COMPACT_PRESET:
    case DIGITAL_PRESET:
        cfg.widget = true;
        cfg.transparent = id == COMPACT_PRESET;
        cfg.horizontal = true;
        cfg.miniGraph = false;
        cfg.borderWidth = 0;
        cfg.padding = 3;
        cfg.frameWidth = cfg.frameHeight = 0;
        cfg.exactSize = false;
        cfg.unit = np::AutoBytes;
        cfg.backgroundOpacity = 35;
        break;
    case INTERVAL: {
        if (notification != CBN_SELCHANGE)
            return;
        int a[] = {250, 500, 1000, 2000, 3000};
        int i = selection(id);
        if (i >= 0 && i < 5)
            cfg.interval = a[i];
        SetTimer(mainWindow, 1, cfg.interval, nullptr);
        break;
    }
    case GRAPH_WINDOW: {
        if (notification != CBN_SELCHANGE)
            return;
        int a[] = {30, 60, 120, 300};
        int i = selection(id);
        if (i >= 0 && i < 4)
            cfg.historySeconds = a[i];
        break;
    }
    case COLOR_DOWN:
        chooseColor(cfg.download);
        break;
    case COLOR_UP:
        chooseColor(cfg.upload);
        break;
    case COLOR_BG:
        chooseColor(cfg.background);
        break;
    case COLOR_TEXT:
        if (!fromPalette) chooseColor(cfg.text);
        break;
    case TOGGLE_BOLD:
        cfg.bold = !cfg.bold;
        break;
    case TOGGLE_GRAPH:
        cfg.miniGraph = !cfg.miniGraph;
        break;
    case TOGGLE_TRANSPARENT:
        cfg.transparent = !cfg.transparent;
        break;
    case TOGGLE_TOP:
        cfg.topmost = !cfg.topmost;
        break;
    case TOGGLE_CLICK:
        cfg.clickThrough = !cfg.clickThrough;
        break;
    case TOGGLE_LOCK:
        cfg.locked = !cfg.locked;
        break;
    case TOGGLE_STARTUP:
        setStartup(!startupEnabled());
        break;
    case TOGGLE_START_HIDDEN:
        cfg.startHidden = !cfg.startHidden;
        break;
    case TOGGLE_CLOSE:
        cfg.closeToTray = !cfg.closeToTray;
        break;
    case TOGGLE_THEME:
        cfg.light = !cfg.light;
        break;
    case SAVE_BUDGET: {
        BOOL capok = false, dayok = false;
        UINT cap = GetDlgItemInt(mainWindow, CAP_EDIT, &capok, FALSE),
             day = GetDlgItemInt(mainWindow, DAY_EDIT, &dayok, FALSE);
        if (!capok || !dayok || cap > 100000 || day < 1 || day > 28) {
            MessageBoxW(mainWindow, L"Enter a budget from 0 to 100000 GiB and a reset day from 1 to 28.", APP,
                        MB_ICONWARNING);
            return;
        }
        cfg.capGiB = cap;
        cfg.resetDay = day;
        lastAlertCycle.clear();
        break;
    }
    case RESET_DEFAULTS: {
        Settings defaults;
        cfg.font = defaults.font;
        cfg.fontSize = defaults.fontSize;
        cfg.bold = defaults.bold;
        cfg.italic = defaults.italic;
        cfg.underline = defaults.underline;
        cfg.shadow = defaults.shadow;
        cfg.textOpacity = defaults.textOpacity;
        cfg.columnGap = defaults.columnGap;
        cfg.rowGap = defaults.rowGap;
        cfg.horizontal = defaults.horizontal;
        cfg.miniGraph = false;
        cfg.unit = np::AutoBytes;
        cfg.borderWidth = 0;
        cfg.padding = 3;
        cfg.frameWidth = cfg.frameHeight = 0;
        cfg.exactSize = false;
        cfg.borderColor = defaults.borderColor;
        cfg.download = defaults.download;
        cfg.upload = defaults.upload;
        cfg.background = defaults.background;
        cfg.text = defaults.text;
        cfg.backgroundOpacity = 35;
        cfg.transparent = defaults.transparent;
        cfg.light = false;
        cfg.clickThrough = false;
        cfg.topmost = true;
        break;
    }
    case RESTORE_METER:
        cfg.widgetX = INT_MIN;
        cfg.widgetY = INT_MIN;
        cfg.widget = true;
        cfg.clickThrough = false;
        cfg.locked = false;
        applyWidget(true);
        break;
    case RESUME_METER:
        cfg.clickThrough = false;
        cfg.locked = false;
        break;
    case OPEN_FOLDER:
        ShellExecuteW(mainWindow, L"open", dataDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return;
    case RESET_SESSION:
        sessionDown = sessionUp = 0;
        peakDown = peakUp = 0;
        break;
    case EXPORT_SETTINGS: {
        saveSettings();
        wstring path;
        if (fileDialog(path, true, L"INI settings (*.ini)\0*.ini\0\0", L"ini", L"NetPulse-settings.ini")) {
            if (!CopyFileW(settingsPath.c_str(), path.c_str(), FALSE))
                MessageBoxW(mainWindow, L"Settings could not be exported.", APP, MB_ICONERROR);
        }
        return;
    }
    case IMPORT_SETTINGS: {
        wstring path;
        if (fileDialog(path, false, L"INI settings (*.ini)\0*.ini\0\0", L"ini", L"")) {
            wchar_t section[4096];
            if (!GetPrivateProfileSectionW(L"NetPulse", section, 4096, path.c_str())) {
                MessageBoxW(mainWindow, L"This file does not contain NetPulse settings.", APP,
                            MB_ICONWARNING);
                return;
            }
            wstring original = settingsPath;
            settingsPath = path;
            loadSettings();
            settingsPath = original;
            enableMeter(false);
            sampleBluetooth(GetTickCount64());
            resetBaselines();
            SetTimer(mainWindow, 1, cfg.interval, nullptr);
            applyWidget(true);
        }
        break;
    }
    case EXIT_APP:
        quitting = true;
        DestroyWindow(mainWindow);
        return;
    default:
        return;
    }
    // Keep the native font/opacity drop-down alive while arrow keys or type-ahead
    // move through its choices. Focus and text input should survive each preview.
    if (id == FONT_FAMILY || id == TEXT_OPACITY || id == FIELD_GAP ||
        id == TOGGLE_BOLD || id == TOGGLE_ITALIC || id == TOGGLE_UNDERLINE || id == TOGGLE_SHADOW ||
        id == FIT_TEXT || id == COLOR_TEXT) {
        renderWidget();
        saveSettings();
        if (id == COLOR_TEXT) {
            SetDlgItemTextW(mainWindow, COLOR_TEXT, hexColor(cfg.text).c_str());
            for (int i = 0; i < int(std::size(swatches)); ++i)
                if (HWND swatch = GetDlgItem(mainWindow, SWATCH + i))
                    InvalidateRect(swatch, nullptr, FALSE);
        }
        InvalidateRect(mainWindow, nullptr, FALSE);
        if (HWND active = GetDlgItem(mainWindow, id))
            InvalidateRect(active, nullptr, FALSE);
        return;
    }
    applyWidget();
    saveSettings();
    rebuildControls();
    BOOL dark = !cfg.light;
    DwmSetWindowAttribute(mainWindow, 20, &dark, sizeof(dark));
}
// Both the meter and its preview must measure and draw the same font in physical pixels.
struct MeterFont {
    FontFamily family{cfg.font.c_str()};
    const bool missing = family.GetLastStatus() != Ok;
    const FontFamily *face = missing ? FontFamily::GenericSansSerif() : &family;
    int requested = (cfg.bold ? FontStyleBold : 0) | (cfg.italic ? FontStyleItalic : 0);
    int availableStyle() const {
        for (int style : {requested, requested & FontStyleBold, requested & FontStyleItalic,
                          int(FontStyleRegular), int(FontStyleBold), int(FontStyleItalic)})
            if (face->IsStyleAvailable(style)) return style;
        return FontStyleRegular;
    }
    int style = availableStyle();
    Font font{face, float(cfg.fontSize), style | (cfg.underline ? FontStyleUnderline : 0), UnitPixel};
};
struct WidgetMetrics {
    np::WidgetLayout layout;
    float arrowWidth;
    bool limitedStyle, missingFont;
};
WidgetMetrics measureWidget() {
    Bitmap scratch(1, 1, PixelFormat32bppPARGB);
    Graphics g(&scratch);
    MeterFont meter;
    auto &font = meter.font;
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(format.GetFormatFlags() | StringFormatFlagsNoWrap |
                          StringFormatFlagsMeasureTrailingSpaces);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    auto measure = [&](const wstring &value) {
        RectF bounds;
        g.MeasureString(value.c_str(), int(value.size()), &font, PointF(0, 0), &format, &bounds);
        // Reserve a little overhang for slanted glyphs and the one-pixel shadow.
        return std::ceil(bounds.Width) + 2.f + (cfg.italic ? std::ceil(cfg.fontSize * .14f) : 0.f) +
               (cfg.shadow ? 1.f : 0.f);
    };
    float numberWidth =
        std::max(measure(np::speed(current.down, cfg.unit)), measure(np::speed(current.up, cfg.unit)));
    // Reserve one compact numeric field so automatic unit changes do not jitter.
    if (cfg.unit == np::AutoBytes) {
        for (const wchar_t *unit : {L"B/s", L"KB/s", L"MB/s", L"GB/s", L"TB/s"})
            numberWidth = std::max(numberWidth, measure(L"888.88 " + wstring(unit)));
    } else {
        numberWidth = std::max(numberWidth, measure(np::speed(888888., cfg.unit)));
    }
    float arrow = std::max(measure(L"↓"), measure(L"↑"));
    if (cfg.bluetooth) {
        arrow = std::max(arrow, measure(cfg.blueCaster && cfg.encoderRate ? L"LDAC" : L"BT"));
        numberWidth = std::max({numberWidth, measure(L"8888 kbps"), measure(bluetoothReading())});
    }
    return {np::widgetLayout(numberWidth + arrow + 4, font.GetHeight(&g) + (cfg.shadow ? 4 : 2),
                             cfg.horizontal, cfg.miniGraph, cfg.padding, cfg.borderWidth,
                             cfg.frameWidth, cfg.frameHeight, cfg.bluetooth ? 3 : 2,
                             cfg.exactSize, cfg.columnGap, cfg.rowGap),
            arrow, meter.style != meter.requested, meter.missing};
}
void clampWidget(int &x, int &y, SIZE size) {
    x = std::clamp(x, -1000000, 1000000);
    y = std::clamp(y, -1000000, 1000000);
    RECT r{x, y, x + size.cx, y + size.cy};
    HMONITOR m = MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(m, &mi))
        return;
    x = std::clamp(x, int(mi.rcWork.left), std::max(int(mi.rcWork.left), int(mi.rcWork.right - size.cx)));
    y = std::clamp(y, int(mi.rcWork.top), std::max(int(mi.rcWork.top), int(mi.rcWork.bottom - size.cy)));
}
void drawWidget(Graphics &g, const WidgetMetrics &m) {
    g.Clear(Color(0, 0, 0, 0));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    // ClearType is not valid on a per-pixel transparent surface.
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    const auto &l = m.layout;
    if (!cfg.transparent)
        fill(g, 0, 0, l.width, l.height, col(cfg.background, np::opacityAlpha(cfg.backgroundOpacity)));
    if (cfg.borderWidth > 0) {
        float b = std::min({float(cfg.borderWidth), l.width / 2, l.height / 2});
        fill(g, 0, 0, l.width, b, col(cfg.borderColor));
        fill(g, 0, l.height - b, l.width, b, col(cfg.borderColor));
        fill(g, 0, b, b, l.height - 2 * b, col(cfg.borderColor));
        fill(g, l.width - b, b, b, l.height - 2 * b, col(cfg.borderColor));
    }
    MeterFont meter;
    auto &font = meter.font;
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(format.GetFormatFlags() | StringFormatFlagsNoWrap);
    format.SetLineAlignment(StringAlignmentCenter);
    g.SetClip(RectF(l.inset, l.inset, l.width - 2 * l.inset, l.height - 2 * l.inset));
    const BYTE alpha = np::opacityAlpha(cfg.textOpacity);
    SolidBrush shade(Color(BYTE(alpha * 3 / 4), 0, 0, 0));
    auto drawRun = [&](const wchar_t *s, RectF area, COLORREF color) {
        if (cfg.shadow) {
            RectF offset = area;
            offset.Offset(1.f, 1.f);
            g.DrawString(s, -1, &font, offset, &format, &shade);
        }
        SolidBrush brush(col(color, alpha));
        g.DrawString(s, -1, &font, area, &format, &brush);
    };
    auto line = [&](int index, const wchar_t *arrow, const wstring &number, COLORREF accent) {
        float x = l.inset + (cfg.horizontal ? index * (l.fieldWidth + l.columnGap) : 0);
        float y = l.contentTop + (cfg.horizontal ? 0 : index * (l.rowHeight + l.rowGap));
        if (l.fieldWidth <= m.arrowWidth + 4) return;
        drawRun(arrow, RectF(x, y, m.arrowWidth + 2, l.rowHeight), accent);
        drawRun(number.c_str(), RectF(x + m.arrowWidth + 4, y, l.fieldWidth - m.arrowWidth - 4, l.rowHeight),
                cfg.text);
    };
    line(0, L"↓", np::speed(current.down, cfg.unit), cfg.download);
    line(1, L"↑", np::speed(current.up, cfg.unit), cfg.upload);
    if (cfg.bluetooth) line(2, bluetoothLabel().c_str(), bluetoothReading(), RGB(99, 179, 255));
    if (cfg.miniGraph && l.graphY + 26 <= l.height - l.inset)
        drawGraph(g, l.inset, l.graphY, l.width - 2 * l.inset, 26, true);
}
void drawTextPreview(Graphics &g, float x, float y, float width) {
    const auto m = measureWidget();
    const auto &l = m.layout;
    auto t = theme();
    roundRect(g, x, y, width, 90, 8, cfg.light ? Color(187, 206, 223) : Color(48, 67, 91), t.border);
    Bitmap preview(int(l.width), int(l.height), PixelFormat32bppPARGB);
    if (preview.GetLastStatus() == Ok) {
        {
            Graphics canvas(&preview);
            drawWidget(canvas, m);
        }
        float scale = std::min({1.f / dpiScale, (width - 16) / l.width, 76.f / l.height});
        float w = l.width * scale, h = l.height * scale;
        float dx = std::round((x + (width - w) / 2) * dpiScale) / dpiScale;
        float dy = std::round((y + (90 - h) / 2) * dpiScale) / dpiScale;
        g.DrawImage(&preview, RectF(dx, dy, w, h));
    }
    wstring dimensions = std::to_wstring(int(l.width)) + L" × " + std::to_wstring(int(l.height)) + L" px";
    bool reduced = l.width > (width - 16) * dpiScale || l.height > 76 * dpiScale;
    wstring detail = l.clipped ? L"Clipped · use Fit bar to text" :
                     m.missingFont ? L"Font unavailable · using fallback" :
                     m.limitedStyle ? L"Font lacks this style" :
                     !cfg.widget ? L"Meter hidden" :
                     reduced ? L"Scaled preview" : L"Actual size";
    text(g, detail, x, y + 96, width - 100, 22, 11, l.clipped ? t.accent : t.muted);
    text(g, dimensions, x, y + 96, width, 22, 11, t.accent, true, StringAlignmentFar);
}
void renderWidget() {
    if (!widgetWindow || !cfg.widget)
        return;
    WidgetMetrics m = measureWidget();
    SIZE size{LONG(m.layout.width), LONG(m.layout.height)};
    RECT rect;
    GetWindowRect(widgetWindow, &rect);
    // Expanding a font near the right edge may temporarily move the meter.
    // Restore its preferred origin as it shrinks, without moving it during a drag.
    int x = movingWidget || cfg.widgetX == INT_MIN ? rect.left : cfg.widgetX;
    int y = movingWidget || cfg.widgetY == INT_MIN ? rect.top : cfg.widgetY;
    clampWidget(x, y, size);
    POINT destination{x, y};
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy; // top-down, premultiplied BGRA
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = nullptr;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!mem || !dib || !pixels) {
        widgetError = GetLastError();
        if (dib)
            DeleteObject(dib);
        if (mem)
            DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        return;
    }
    auto old = SelectObject(mem, dib);
    {
        Bitmap surface(size.cx, size.cy, size.cx * 4, PixelFormat32bppPARGB, static_cast<BYTE *>(pixels));
        Graphics g(&surface);
        drawWidget(g, m);
        g.Flush(FlushIntentionSync);
    }
    POINT source{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    bool ok = UpdateLayeredWindow(widgetWindow, screen, &destination, &size, mem, &source, 0, &blend,
                                  ULW_ALPHA) != FALSE;
    widgetError = ok ? 0 : GetLastError();
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    if (ok) {
        renderedSize = size;
        // Expose the rendered reading to assistive tools on this custom-drawn window.
        wstring name = L"NetPulse floating meter";
        if (cfg.bluetooth) {
            name += L" | " + bluetoothLabel() + L" " + bluetoothReading();
            if (cfg.blueCaster) name += L" | " + bluetoothDetail();
        }
        SetWindowTextW(widgetWindow, name.c_str());
    }
}
void applyWidget(bool place) {
    if (!widgetWindow)
        return;
    WidgetMetrics m = measureWidget();
    SIZE size{LONG(m.layout.width), LONG(m.layout.height)};
    LONG_PTR ex = GetWindowLongPtrW(widgetWindow, GWL_EXSTYLE);
    LONG_PTR next = cfg.clickThrough ? (ex | WS_EX_TRANSPARENT) : (ex & ~WS_EX_TRANSPARENT);
    if (ex != next)
        SetWindowLongPtrW(widgetWindow, GWL_EXSTYLE, next);
    int x = cfg.widgetX, y = cfg.widgetY;
    if (x == INT_MIN || y == INT_MIN) {
        RECT work;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        x = work.right - size.cx - px(16);
        y = work.bottom - size.cy - px(10);
        place = true;
    }
    clampWidget(x, y, size);
    if (place) {
        cfg.widgetX = x;
        cfg.widgetY = y;
    }
    // No SetLayeredWindowAttributes: mixing it with UpdateLayeredWindow breaks alpha updates.
    SetWindowPos(widgetWindow, cfg.topmost ? HWND_TOPMOST : HWND_NOTOPMOST, x, y, size.cx, size.cy,
                 SWP_NOACTIVATE);
    renderWidget();
    ShowWindow(widgetWindow, cfg.widget ? SW_SHOWNOACTIVATE : SW_HIDE);
}
void trayMenu(HWND owner) {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 400, L"Open NetPulse");
    AppendMenuW(m, MF_STRING, 401, L"Customize text...");
    AppendMenuW(m, MF_STRING | (cfg.fontSize == MAX_FONT ? MF_GRAYED : 0), FONT_LARGER, L"Larger text (+1 px)");
    AppendMenuW(m, MF_STRING | (cfg.fontSize == MIN_FONT ? MF_GRAYED : 0), FONT_SMALLER, L"Smaller text (−1 px)");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (cfg.widget ? MF_CHECKED : 0), SHOW_WIDGET, L"Floating meter");
    AppendMenuW(m, MF_STRING | (paused ? MF_CHECKED : 0), PAUSE, L"Pause monitoring");
    AppendMenuW(m, MF_STRING | (cfg.topmost ? MF_CHECKED : 0), TOGGLE_TOP, L"Always on top");
    AppendMenuW(m, MF_STRING | (cfg.clickThrough ? MF_CHECKED : 0), TOGGLE_CLICK, L"Click through meter");
    AppendMenuW(m, MF_STRING | (cfg.locked ? MF_CHECKED : 0), TOGGLE_LOCK, L"Lock meter position");
    AppendMenuW(m, MF_STRING, RESTORE_METER, L"Restore meter to screen");
    AppendMenuW(m, MF_STRING | (cfg.bluetooth ? MF_CHECKED : 0), TOGGLE_BLUETOOTH, L"Bluetooth rate");
    AppendMenuW(m, MF_STRING, DIGITAL_PRESET, L"Classic rectangular bar preset");
    AppendMenuW(m, MF_STRING, COMPACT_PRESET, L"Compact text-only preset");
    AppendMenuW(m, MF_STRING | (!cfg.transparent ? MF_CHECKED : 0), TOGGLE_TRANSPARENT, L"Show background");
    AppendMenuW(m, MF_STRING | (cfg.miniGraph ? MF_CHECKED : 0), TOGGLE_GRAPH, L"Mini activity graph");
    AppendMenuW(m, MF_STRING | (startupEnabled() ? MF_CHECKED : 0), TOGGLE_STARTUP, L"Start with Windows");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, EXIT_APP, L"Quit NetPulse");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(owner);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, owner, nullptr);
    DestroyMenu(m);
    PostMessageW(owner, WM_NULL, 0, 0);
    if (c == 400)
        bringMain();
    else if (c == 401) {
        page = 3;
        settingsTab = textTab;
        rebuildControls();
        bringMain();
    } else if (c)
        command(c);
}
void paint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    RECT r;
    GetClientRect(hwnd, &r);
    if (r.right > 0 && r.bottom > 0) {
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, r.right, r.bottom);
        auto old = SelectObject(mem, bm);
        {
            Graphics g(mem);
            drawMain(g, r.right, r.bottom);
        }
        BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bm);
        DeleteDC(mem);
    }
    EndPaint(hwnd, &ps);
}
LRESULT CALLBACK WidgetProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(w, &ps);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_NCPAINT:
        return 0;
    case WM_LBUTTONDOWN:
        if (!cfg.locked) {
            ReleaseCapture();
            SendMessageW(w, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        bringMain();
        return 0;
    case WM_CONTEXTMENU:
        trayMenu(w);
        return 0;
    case WM_ENTERSIZEMOVE:
        movingWidget = true;
        return 0;
    case WM_EXITSIZEMOVE: {
        movingWidget = false;
        RECT r;
        GetWindowRect(w, &r);
        cfg.widgetX = r.left;
        cfg.widgetY = r.top;
        saveSettings();
        return 0;
    }
    case WM_CLOSE:
        cfg.widget = false;
        saveSettings();
        ShowWindow(w, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
LRESULT CALLBACK MainProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == taskbarCreated && taskbarCreated) {
        trayReady = false;
        trayRetries = 0;
        addTray();
        return 0;
    }
    switch (msg) {
    case WM_CREATE:
        mainWindow = w;
        SetTimer(w, 1, cfg.interval, nullptr);
        return 0;
    case WM_PAINT:
        paint(w);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_NOTIFY: {
        auto *hdr = reinterpret_cast<NMHDR *>(lp);
        if (hdr->code == NM_CUSTOMDRAW && (hdr->idFrom == SIZE_SLIDER || hdr->idFrom == ALPHA_SLIDER))
            return drawSlider(reinterpret_cast<NMCUSTOMDRAW *>(lp));
        break;
    }
    case WM_HSCROLL:
        if (lp) {
            HWND track = reinterpret_cast<HWND>(lp);
            scrollText(GetDlgCtrlID(track), track, LOWORD(wp));
        }
        return 0;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, cfg.light ? RGB(24,34,52) : RGB(229,243,250));
        SetBkColor(dc, cfg.light ? RGB(250,252,255) : RGB(23,40,56));
        return reinterpret_cast<LRESULT>(editBrush);
    }
    case WM_DRAWITEM: {
        auto *item = reinterpret_cast<DRAWITEMSTRUCT *>(lp);
        if (item->CtlType == ODT_COMBOBOX)
            drawChoice(item);
        else
            drawButton(item);
        return TRUE;
    }
    case WM_COMMAND:
        command(LOWORD(wp), HIWORD(wp));
        return 0;
    case WM_TIMER:
        if (wp == 1)
            poll();
        if (wp == 2 && !trayReady) {
            ++trayRetries;
            addTray();
            if (!trayReady && trayRetries >= 15) {
                KillTimer(w, 2);
                if (np::shouldShowDashboard(backgroundLaunch, requestDashboard, firstRun, cfg.startHidden,
                                            false, true))
                    bringMain();
            }
        }
        return 0;
    case ACTIVATE_APP:
        bringMain();
        return 0;
    case QUIT_APP:
        quitting = true;
        DestroyWindow(w);
        return 0;
    case WM_DPICHANGED: {
        auto *r = reinterpret_cast<RECT *>(lp);
        SetWindowPos(w, nullptr, r->left, r->top, r->right-r->left, r->bottom-r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        rebuildControls();
        return 0;
    }
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED && mainWindow)
            rebuildControls();
        return 0;
    case WM_GETMINMAXINFO: {
        auto *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize = {720, 480};
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (page == 1 || page == 2)
            command(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? NEWER : OLDER);
        return 0;
    case WM_DISPLAYCHANGE:
        applyWidget(true);
        return 0;
    case WM_POWERBROADCAST:
        if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND)
            resetBaselines();
        if (wp == PBT_APMSUSPEND)
            saveUsage();
        return TRUE;
    case WM_QUERYENDSESSION:
        saveSettings();
        saveUsage();
        return TRUE;
    case WM_ENDSESSION:
        if (wp) {
            quitting = true;
            DestroyWindow(w);
        }
        return 0;
    case WM_CLOSE:
        if (cfg.closeToTray && !quitting && trayReady) {
            ShowWindow(w, SW_HIDE);
            return 0;
        }
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        blueMeter.stop();
        bluetoothMeter.shutdown();
        KillTimer(w, 1);
        KillTimer(w, 2);
        saveSettings();
        saveUsage();
        if (trayReady)
            Shell_NotifyIconW(NIM_DELETE, &tray);
        if (widgetWindow)
            DestroyWindow(widgetWindow);
        PostQuitMessage(0);
        return 0;
    case TRAY:
        if (lp == WM_LBUTTONDBLCLK || lp == NIN_SELECT) {
            bringMain();
            return 0;
        }
        if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
            trayMenu(w);
            return 0;
        }
        break;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR commandLine, int show) {
    instance = h;
    (void)commandLine;
    bool quitExisting = false;
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; ++i) {
        if (wcscmp(argv[i], L"--quit") == 0) quitExisting = true;
        if (wcscmp(argv[i], L"--background") == 0)
            backgroundLaunch = true;
        if (wcscmp(argv[i], L"--show-dashboard") == 0)
            requestDashboard = true;
    }
    if (argv)
        LocalFree(argv);
    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\NetPulse.1.0.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND old = nullptr;
        for (int attempt = 0; attempt < 60 && !old; ++attempt) {
            old = FindWindowW(L"NetPulse.Main", nullptr);
            if (!old) Sleep(50);
        }
        if (old && quitExisting) PostMessageW(old, QUIT_APP, 0, 0);
        else if (old && (!backgroundLaunch || requestDashboard)) {
            DWORD pid = 0;
            GetWindowThreadProcessId(old, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(old, ACTIVATE_APP, 0, 0);
        } else if (!old && !backgroundLaunch && !quitExisting) {
            MessageBoxW(nullptr, L"NetPulse is starting or an earlier instance is unresponsive. Try again shortly.",
                        APP, MB_ICONWARNING);
        }
        if (mutex)
            CloseHandle(mutex);
        return 0;
    }
    if (quitExisting) { if (mutex) CloseHandle(mutex); return 0; }
    (void)show;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    WSADATA ws;
    WSAStartup(MAKEWORD(2, 2), &ws);
    GdiplusStartupInput gi;
    GdiplusStartup(&gdiToken, &gi, nullptr);
    INITCOMMONCONTROLSEX ic{sizeof(ic), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&ic);
    HDC dc = GetDC(nullptr);
    dpiScale = GetDeviceCaps(dc, LOGPIXELSX) / 96.f;
    ReleaseDC(nullptr, dc);
    uiFont =
        CreateFontW(-px(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    wchar_t path[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path))) {
        MessageBoxW(nullptr, L"Your local application data folder is unavailable.", APP, MB_ICONERROR);
        return 1;
    }
    dataDir = wstring(path) + L"\\NetPulse";
    CreateDirectoryW(dataDir.c_str(), nullptr);
    settingsPath = dataDir + L"\\settings.ini";
    usagePath = dataDir + L"\\usage.csv";
    bool hadSettings = GetFileAttributesW(settingsPath.c_str()) != INVALID_FILE_ATTRIBUTES;
    bool upgradeSettings = hadSettings && iniInt(L"settingsVersion", 0) < 2;
    bool v2Upgrade = hadSettings && iniInt(L"settingsVersion", 0) == 2;
    bool v3Upgrade = hadSettings && iniInt(L"settingsVersion", 0) == 3;
    bool v4Upgrade = hadSettings && iniInt(L"settingsVersion", 0) == 4;
    firstRun = !hadSettings || upgradeSettings;
    if (upgradeSettings)
        CopyFileW(settingsPath.c_str(), (settingsPath + L".v1-backup").c_str(), TRUE);
    if (v2Upgrade)
        CopyFileW(settingsPath.c_str(), (settingsPath + L".v2-backup").c_str(), TRUE);
    if (v3Upgrade)
        CopyFileW(settingsPath.c_str(), (settingsPath + L".v3-backup").c_str(), TRUE);
    if (v4Upgrade)
        CopyFileW(settingsPath.c_str(), (settingsPath + L".v4-backup").c_str(), TRUE);
    loadSettings();
    if (v2Upgrade) cfg.widget = true;
    // Startup always restores the saved meter, while leaving the dashboard hidden.
    if (backgroundLaunch)
        cfg.widget = true;
    saveSettings();
    usage = np::parseUsage(readBytes(usagePath));
    appIcon = (HICON)LoadImageW(h, MAKEINTRESOURCEW(101), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    if (!appIcon)
        appIcon = LoadIconW(nullptr, IDI_APPLICATION);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = h;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = appIcon;
    wc.hIconSm = appIcon;
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = MainProc;
    wc.lpszClassName = L"NetPulse.Main";
    RegisterClassExW(&wc);
    wc.lpfnWndProc = WidgetProc;
    wc.lpszClassName = L"NetPulse.Widget";
    RegisterClassExW(&wc);
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int width = std::min(px(1160), int(work.right - work.left)),
        height = std::min(px(776), int(work.bottom - work.top));
    mainWindow = CreateWindowExW(
        0, L"NetPulse.Main", L"NetPulse | Network Speed & Data Usage", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        work.left + (work.right - work.left - width) / 2, work.top + (work.bottom - work.top - height) / 2,
        width, height, nullptr, nullptr, h, nullptr);
    if (!mainWindow)
        return 1;
    BOOL dark = !cfg.light;
    DwmSetWindowAttribute(mainWindow, 20, &dark, sizeof(dark));
    widgetWindow =
        CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE, L"NetPulse.Widget",
                        L"NetPulse floating meter", WS_POPUP, 0, 0, 250, 100, nullptr, nullptr, h, nullptr);
    DWMNCRENDERINGPOLICY noFrame = DWMNCRP_DISABLED;
    DwmSetWindowAttribute(widgetWindow, DWMWA_NCRENDERING_POLICY, &noFrame, sizeof(noFrame));
    applyWidget(true);
    enableMeter(!backgroundLaunch);
    addTray();
    poll();
    rebuildControls();
    if (np::shouldShowDashboard(backgroundLaunch, requestDashboard, firstRun, cfg.startHidden, trayReady,
                                false))
        bringMain();
    UpdateWindow(mainWindow);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if ((msg.message == WM_LBUTTONDOWN || msg.message == WM_KEYDOWN) && msg.hwnd &&
            msg.hwnd == GetDlgItem(mainWindow, FONT_PIXELS)) {
            // A click should let the user type over the existing two-digit value immediately.
            if (msg.message == WM_LBUTTONDOWN && GetFocus() != msg.hwnd) {
                SetFocus(msg.hwnd);
                SendMessageW(msg.hwnd, EM_SETSEL, 0, -1);
                continue;
            }
            if (msg.message == WM_KEYDOWN &&
                (msg.wParam == VK_RETURN || msg.wParam == VK_UP || msg.wParam == VK_DOWN)) {
                if (msg.wParam == VK_RETURN)
                    editTextSize(true);
                else
                    updateTextSize(cfg.fontSize + (msg.wParam == VK_UP ? 1 : -1));
                SendMessageW(msg.hwnd, EM_SETSEL, 0, -1);
                continue;
            }
        }
        if (!IsDialogMessageW(mainWindow, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    DeleteObject(uiFont);
    if (editBrush) DeleteObject(editBrush);
    GdiplusShutdown(gdiToken);
    WSACleanup();
    CoUninitialize();
    if (mutex)
        CloseHandle(mutex);
    return 0;
}
