#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>
#define JSMN_STATIC
#define JSMN_STRICT
#define JSMN_PARENT_LINKS
#include "../third-party/jsmn.h"

namespace np {
// Read only the protocol fields we need. Never persist snapshots or device identities.
class BlueJson {
    std::string_view text_;
    std::vector<jsmntok_t> tokens_;
    bool valid(int i) const { return i >= 0 && size_t(i) < tokens_.size(); }
    std::string_view field(int i, jsmntype_t type) const {
        if (!valid(i) || tokens_[i].type != type) return {};
        const auto &t = tokens_[i];
        return text_.substr(t.start, t.end - t.start);
    }
public:
    bool parse(std::string_view src) {
        text_ = src;
        if (src.empty() || src.find('\0') != src.npos) return false;
        size_t capacity = std::max<size_t>(256, tokens_.capacity());
        for (; capacity <= 65536; capacity *= 2) {
            tokens_.resize(capacity);
            jsmn_parser p;
            jsmn_init(&p);
            int n = jsmn_parse(&p, src.data(), src.size(), tokens_.data(), unsigned(capacity));
            if (n == JSMN_ERROR_NOMEM) continue;
            if (n <= 0 || tokens_[0].type != JSMN_OBJECT ||
                src.find_first_not_of(" \r\n\t", tokens_[0].end) != src.npos) return false;
            tokens_.resize(n);
            return true;
        }
        return false;
    }
    int get(int parent, std::string_view key) const {
        if (!valid(parent) || tokens_[parent].type != JSMN_OBJECT) return -1;
        for (int i = parent + 1; valid(i) && tokens_[i].start < tokens_[parent].end; ++i)
            if (tokens_[i].parent == parent && field(i, JSMN_STRING) == key &&
                valid(i + 1) && tokens_[i + 1].parent == i) return i + 1;
        return -1;
    }
    std::string_view str(int obj, std::string_view key) const { return field(get(obj, key), JSMN_STRING); }
    double num(int obj, std::string_view key) const {
        auto s = field(get(obj, key), JSMN_PRIMITIVE);
        if (s.empty() || s.size() > 32 || s.front() < '0' || s.front() > '9') return -1;
        char buf[33]{};
        std::copy(s.begin(), s.end(), buf);
        char *end = nullptr;
        double v = std::strtod(buf, &end);
        return end == buf + s.size() && std::isfinite(v) ? v : -1;
    }
};

struct BlueReading {
    bool connected = false, streaming = false, ldac = false;
    int encoder = 0;
    struct Point { uint64_t tick; double kbps; };
    std::array<Point, 12> samples{};
    size_t next = 0;
    void stream(const BlueJson &j, int obj) {
        const bool active = j.str(obj, "state") == "streaming";
        int info = j.get(obj, "info");
        auto codec = j.str(info, "codec");
        bool isLdac = codec == "LDAC" || codec == "ldac";
        if (!active || !streaming || isLdac != ldac) *this = {};
        connected = true;
        streaming = active;
        ldac = active && isLdac;
        double rate = j.num(info, "bitrate_kbps");
        encoder = ldac && rate > 0 && rate < 10000 ? int(rate) : 0;
    }
    void update(const BlueJson &j, uint64_t tick) {
        if (j.str(0, "type") == "snapshot") {
            *this = {};
            stream(j, j.get(j.get(0, "state"), "stream"));
            return;
        }
        if (j.str(0, "type") != "event") return;
        int event = j.get(0, "event"), value = j.get(event, "value");
        auto kind = j.str(event, "kind");
        if (kind == "stream") stream(j, value);
        if (kind == "link" && streaming) {
            // BlueCaster reports bytes/s including media headers, four samples/s.
            double bps = j.num(value, "bytes_per_second");
            if (bps >= 0 && bps < 1250000)
                samples[next++ % samples.size()] = {tick, bps * 0.008};
        }
    }
    double rate(uint64_t now, unsigned interval) const {
        if (!streaming || !next) return -1;
        auto latest = samples[(next - 1) % samples.size()].tick;
        if (now > latest + 1500) return -1;
        double sum = 0;
        unsigned n = 0;
        for (auto p : samples)
            if (p.tick && latest - p.tick < interval) { sum += p.kbps; ++n; }
        return n ? sum / n : -1;
    }
};
} // namespace np
