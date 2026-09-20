#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace np {
struct Reading {
    uint64_t received = 0, sent = 0;
    bool up = false;
};
struct Delta {
    uint64_t received = 0, sent = 0;
    double down = 0, up = 0;
};
// Every adapter owns a baseline. A new adapter, a reset, or a resume never
// contributes its lifetime counter to the current sample.
class Sampler {
    std::map<std::wstring, Reading> previous;

  public:
    void reset() { previous.clear(); }
    Delta sample(const std::map<std::wstring, Reading> &now, double seconds,
                 const std::vector<std::wstring> &selected) {
        Delta d;
        if (seconds > 0 && seconds <= 10)
            for (const auto &id : selected) {
                auto n = now.find(id);
                auto p = previous.find(id);
                if (n == now.end() || p == previous.end() || !n->second.up || !p->second.up)
                    continue;
                if (n->second.received >= p->second.received)
                    d.received += n->second.received - p->second.received;
                if (n->second.sent >= p->second.sent)
                    d.sent += n->second.sent - p->second.sent;
            }
        previous = now;
        if (seconds > 0) {
            d.down = double(d.received) / seconds;
            d.up = double(d.sent) / seconds;
        }
        return d;
    }
};
// Keep 1.0's persisted unit IDs stable. New installations default to byte units.
enum SpeedUnit {
    AutoBits = 0,
    Kbits,
    Mbits,
    Gbits,
    MebiBytes,
    KibiBytes,
    AutoBytes,
    Bytes,
    KiloBytes,
    MegaBytes,
    GigaBytes
};
// Speed uses decimal SI units unless an explicit IEC option is selected.
inline std::wstring speed(double bytesPerSecond, int unit = AutoBytes) {
    double v = std::isfinite(bytesPerSecond) ? std::max(0.0, bytesPerSecond) : 0.0;
    const wchar_t *suffix = L"bps";
    if (unit >= AutoBytes && unit <= GigaBytes) {
        const wchar_t *names[] = {L"B/s", L"KB/s", L"MB/s", L"GB/s", L"TB/s"};
        int magnitude = unit == AutoBytes ? 0 : unit - Bytes;
        if (unit == AutoBytes) {
            while (v >= 1000.0 && magnitude < 4) {
                v /= 1000.0;
                ++magnitude;
            }
        } else {
            for (int i = 0; i < magnitude; ++i)
                v /= 1000.0;
        }
        std::wostringstream s;
        s << std::fixed << std::setprecision(magnitude == 0 ? 0 : 2) << v << L" " << names[magnitude];
        return s.str();
    } else if (unit == 4) {
        v /= 1048576.;
        suffix = L"MiB/s";
    } else if (unit == 5) {
        v /= 1024.;
        suffix = L"KiB/s";
    } else {
        v *= 8;
        if (unit == 1) {
            v /= 1000;
            suffix = L"Kbps";
        } else if (unit == 2) {
            v /= 1000000;
            suffix = L"Mbps";
        } else if (unit == 3) {
            v /= 1000000000;
            suffix = L"Gbps";
        } else if (v >= 1e9) {
            v /= 1e9;
            suffix = L"Gbps";
        } else if (v >= 1e6) {
            v /= 1e6;
            suffix = L"Mbps";
        } else if (v >= 1e3) {
            v /= 1e3;
            suffix = L"Kbps";
        }
    }
    std::wostringstream s;
    s << std::fixed << std::setprecision(v < 100 ? 2 : 1) << v << L" " << suffix;
    return s.str();
}
inline std::wstring data(uint64_t bytes) {
    double v = double(bytes);
    const wchar_t *names[] = {L"B", L"KiB", L"MiB", L"GiB", L"TiB"};
    int i = 0;
    while (v >= 1024 && i < 4) {
        v /= 1024;
        i++;
    }
    std::wostringstream s;
    s << std::fixed << std::setprecision(i ? 2 : 0) << v << L" " << names[i];
    return s.str();
}
struct Usage {
    uint64_t down = 0, up = 0;
};
inline bool validDay(const std::string &s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-')
        return false;
    for (size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
            return false;
    int y = std::stoi(s.substr(0, 4)), m = std::stoi(s.substr(5, 2)), d = std::stoi(s.substr(8, 2));
    if (y < 2000 || y > 9999 || m < 1 || m > 12 || d < 1)
        return false;
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))
        days[1] = 29;
    return d <= days[m - 1];
}
inline std::map<std::string, Usage> parseUsage(const std::string &csv) {
    std::map<std::string, Usage> result;
    std::istringstream in(csv);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        std::string day, d, u, extra;
        if (!std::getline(row, day, ',') || !std::getline(row, d, ',') || !std::getline(row, u, ','))
            continue;
        if (!u.empty() && u.back() == '\r')
            u.pop_back();
        if (!validDay(day) || d.empty() || u.empty() ||
            d.find_first_not_of("0123456789") != std::string::npos ||
            u.find_first_not_of("0123456789") != std::string::npos)
            continue;
        try {
            auto down = std::stoull(d);
            auto up = std::stoull(u);
            result[day] = {down, up};
        } catch (...) {
        }
    }
    return result;
}
inline std::string usageCSV(const std::map<std::string, Usage> &rows) {
    std::ostringstream s;
    s << "date,download_bytes,upload_bytes\r\n";
    for (auto &[date, v] : rows) {
        s << date << ',' << v.down << ',' << v.up << "\r\n";
    }
    return s.str();
}
inline std::string cycleStart(int year, int month, int day, int resetDay) {
    resetDay = std::clamp(resetDay, 1, 28);
    if (day < resetDay && --month == 0) {
        month = 12;
        year--;
    }
    std::ostringstream s;
    s << std::setfill('0') << std::setw(4) << year << '-' << std::setw(2) << month << '-' << std::setw(2)
      << resetDay;
    return s.str();
}
} // namespace np
