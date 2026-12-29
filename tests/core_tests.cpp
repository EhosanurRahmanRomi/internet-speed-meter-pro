#include "../src/bluecaster.h"
#include "../src/core.h"
#include "../src/bluetooth_core.h"
#include "../src/widget_model.h"
#include <cassert>
#include <iostream>
int main() {
    // Protocol frames: distinguish codec bitrate from actual media bytes.
    np::BlueJson json;
    np::BlueReading reading;
    auto ingest = [&](const std::string &s, uint64_t t) {
        assert(json.parse(s));
        reading.update(json, t);
    };
    assert(!json.parse("{"));
    assert(!json.parse("{}{}"));
    ingest(R"({"type":"snapshot","state":{"other":{"state":"idle"},"stream":{"state":"streaming","info":{"codec":"LDAC","bitrate_kbps":990}}}})", 10);
    assert(reading.connected && reading.ldac && reading.encoder == 990 && reading.rate(11, 1000) < 0);
    ingest(R"({"type":"event","event":{"kind":"link","value":{"bytes_per_second":126000.0}}})", 250);
    assert(reading.rate(300, 1000) == 1008);
    ingest(R"({"type":"event","event":{"kind":"link","value":{"bytes_per_second":84000}}})", 500);
    assert(reading.rate(500, 1000) == 840 && reading.rate(510, 250) == 672);
    ingest(R"({"type":"event","event":{"kind":"stream","value":{"state":"streaming","info":{"codec":"LDAC","bitrate_kbps":660}}}})", 510);
    assert(reading.encoder == 660 && reading.rate(520, 1000) == 840);
    ingest(R"({"type":"event","event":{"kind":"link","value":{"bytes_per_second":"bad"}}})", 550);
    assert(reading.rate(560, 1000) == 840 && reading.rate(2500, 1000) < 0);
    ingest(R"({"type":"event","event":{"kind":"stream","value":{"state":"idle"}}})", 2700);
    assert(!reading.streaming && !reading.encoder && reading.rate(2700, 1000) < 0);
    ingest(R"({"type":"event","event":{"kind":"stream","value":{"state":"streaming","info":{"codec":"AAC","bitrate_kbps":256}}}})", 2800);
    assert(!reading.ldac && !reading.encoder && reading.rate(2800, 1000) < 0);
    ingest(R"({"type":"event","event":{"kind":"link","value":{"bytes_per_second":0}}})", 3000);
    assert(reading.rate(3000, 1000) == 0);
    std::cout << "BlueCaster stream, rate, idle, reconnect and stale sample tests passed.\n";
    np::Sampler s;
    std::vector<std::wstring> ids = {L"wifi"};
    assert(s.sample({{L"wifi", {1000, 2000, true}}}, 1, ids).received == 0);
    auto d = s.sample({{L"wifi", {3000, 2400, true}}}, .5, ids);
    assert(d.received == 2000 && d.down == 4000 && d.up == 800);
    assert(s.sample({{L"wifi", {10, 20, true}}}, 1, ids).received == 0);
    assert(s.sample({{L"wifi", {9000, 9000, true}}}, 40, ids).received == 0);
    assert(s.sample({{L"wifi", {9010, 9050, false}}}, 1, ids).received == 0);
    assert(s.sample({{L"wifi", {10000, 10000, true}}}, 1, ids).received == 0);
    assert(s.sample({{L"new", {90000000, 500, true}}}, 1, {L"new"}).received == 0);
    d = s.sample({{L"new", {90000200, 600, true}}, {L"wifi", {10, 10, true}}}, 2, {L"new", L"wifi"});
    assert(d.received == 200 && d.down == 100);
    s.reset();
    assert(s.sample({{L"new", {99000000, 9000, true}}}, 1, {L"new"}).received == 0);
    assert(s.sample({{L"new", {99001000, 9100, true}}}, 0, {L"new"}).received == 0);
    assert(np::speed(125000, np::AutoBits) == L"1.00 Mbps");
    assert(np::speed(1048576, 4) == L"1.00 MiB/s");
    assert(np::speed(-10) == L"0 B/s");
    assert(np::speed(0) == L"0 B/s");
    assert(np::speed(999) == L"999 B/s");
    assert(np::speed(1000) == L"1.00 KB/s");
    assert(np::speed(25000) == L"25.00 KB/s");
    assert(np::speed(1000000) == L"1.00 MB/s");
    assert(np::speed(3750000) == L"3.75 MB/s"); // 30 Mbps = 3.75 MB/s
    assert(np::speed(1000000000) == L"1.00 GB/s");
    assert(np::speed(1e12) == L"1.00 TB/s");
    assert(np::speed(1000, np::Bytes) == L"1000 B/s");
    assert(np::speed(125000, np::MegaBytes) == L"0.12 MB/s");
    assert(np::speed(1500000, np::KiloBytes) == L"1500.00 KB/s");
    assert(np::speed(125000, np::Mbits) == L"1.00 Mbps");
    auto compact = np::widgetLayout(100, 17, false, false, 3, 0, 0, 0);
    assert(compact.width == 106 && compact.height == 40 && compact.inset == 3);
    auto noPadding = np::widgetLayout(100, 17, false, false, 0, 0, 0, 0);
    assert(noPadding.width == 100 && noPadding.height == 34);
    auto framed = np::widgetLayout(100, 17, false, false, 3, 4, 0, 0);
    assert(framed.width == compact.width + 8 && framed.height == compact.height + 8);
    auto graph = np::widgetLayout(100, 17, false, true, 3, 0, 0, 0);
    assert(graph.height == compact.height + 28);
    auto horizontal = np::widgetLayout(100, 17, true, false, 3, 0, 0, 0);
    assert(horizontal.height == 23 && horizontal.width == 216);
    auto small = np::widgetLayout(100, 17, false, false, 3, 0, 20, 10);
    assert(small.width == compact.width && small.height == compact.height);
    auto custom = np::widgetLayout(100, 17, false, false, 3, 0, 220, 80);
    assert(custom.width == 220 && custom.height == 80);
    assert(!np::shouldShowDashboard(true, false, false, false, true, false));
    assert(!np::shouldShowDashboard(true, false, true, true, false, false)); // Explorer still starting
    assert(np::shouldShowDashboard(true, false, false, true, false, true));  // Recovery after retry timeout
    assert(np::shouldShowDashboard(false, true, false, true, true, false));  // Explicit shortcut
    assert(np::shouldShowDashboard(false, false, true, true, true, false));  // First run
    assert(!np::shouldShowDashboard(false, false, false, true, true, false));
    assert(np::data(1073741824) == L"1.00 GiB");
    assert(np::cycleStart(2026, 1, 2, 15) == "2025-12-15");
    assert(np::cycleStart(2026, 9, 15, 15) == "2026-09-15");
    assert(np::validDay("2024-02-29"));
    assert(!np::validDay("2025-02-29"));
    auto rows =
        np::parseUsage("date,download_bytes,upload_bytes\r\n2026-09-19,123,456\r\n2026-02-31,9,9\r\n2026-09-"
                       "20,-1,22\r\n2026-09-21,xx,4\r\n2026-09-22,18446744073709551616,1\r\n");
    assert(rows.size() == 1 && rows.begin()->second.up == 456);
    assert(np::parseUsage(np::usageCSV(rows)).begin()->second.down == 123);
    assert(np::opacityAlpha(0) == 0 && np::opacityAlpha(35) == 89);
    assert(np::opacityAlpha(100) == 255 && np::opacityAlpha(-10) == 0);
    assert(np::opacityAlpha(10) == 26 && np::opacityAlpha(60) == 153 && np::opacityAlpha(101) == 255);
    auto wide = np::widgetLayout(100, 17, true, false, 3, 0, 5, 5, 3, false, 24, 12);
    assert(wide.width == 354 && wide.height == 23 && wide.columnGap == 24 && wide.rowGap == 0);
    assert(!wide.clipped && wide.fieldWidth == 100);
    auto rowsWithGaps = np::widgetLayout(100, 17, false, true, 3, 0, 0, 0, 3, false, 24, 12);
    assert(rowsWithGaps.height == 109 && rowsWithGaps.width == 106 && rowsWithGaps.rowGap == 12);
    assert(rowsWithGaps.graphY == 78 && !rowsWithGaps.clipped && rowsWithGaps.columnGap == 0);
    auto squeezed = np::widgetLayout(100, 17, false, true, 0, 0, 0, 54, 3, true, 4, 32);
    assert(squeezed.clipped && squeezed.rowGap == 1.5f && squeezed.graphY == 54);
    auto exact = np::widgetLayout(100, 17, true, false, 3, 0, 305, 23, 3, true);
    assert(exact.width == 305 && exact.height == 23 && exact.fieldWidth == 93);
    auto tiny = np::widgetLayout(100, 17, true, true, 24, 8, 12, 8, 3, true);
    assert(tiny.clipped && tiny.width == 12 && tiny.height == 8 && tiny.fieldWidth >= 0);
    assert(np::shouldShowDashboard(false, false, false, true, false, false));
    const np::BluetoothAddress address{1,2,3,4,5,6};
    np::BluetoothTraffic bt(address, 9);
    auto packet = [](unsigned device, uint8_t endpoint, uint8_t type, uint8_t info,
                     std::vector<uint8_t> body) {
        std::vector<uint8_t> p(27, 0);
        p[0] = 27; p[16] = info; p[19] = uint8_t(device); p[21] = endpoint; p[22] = type;
        p[23] = uint8_t(body.size());
        p.insert(p.end(), body.begin(), body.end());
        return p;
    };
    auto accept = [&](const auto &p) { return bt.accept(p.data(), p.size()); };
    assert(accept(packet(9, 2, 3, 0, {0x42,0,3,0,7,8,9})) == 0);
    assert(accept(packet(9, 0x81, 1, 1, {3,11,0,0x42,0,1,2,3,4,5,6,1,0})) == 0);
    assert(bt.connected());
    assert(accept(packet(8, 2, 3, 0, {0x42,0,3,0,7,8,9})) == 0);
    assert(accept(packet(9, 0x82, 3, 1, {0x42,0,3,0,7,8,9})) == 0);
    assert(accept(packet(9, 2, 3, 0, {0x43,0,3,0,7,8,9})) == 0);
    assert(accept(packet(9, 2, 3, 0, {0x42,0,3,0,7})) == 0);
    assert(accept(packet(9, 2, 3, 0, {8,9})) == 3);
    assert(accept(packet(9, 2, 3, 0, {0x42,0x20,3,0,7,8,9})) == 3);
    assert(accept(packet(9, 0x81, 1, 1, {5,4,0,0x42,0,0x13})) == 0);
    assert(!bt.connected());
    assert(accept(packet(9, 2, 3, 0, {0x42,0,3,0,7,8,9})) == 0);
    auto malformed = packet(9, 2, 3, 0, {1,2});
    malformed[23] = 200;
    assert(accept(malformed) == 0);
    std::cout
        << "All core tests passed: rates, resets, reconnects, gaps, adapter changes, units, billing "
           "cycles, CSV validation, automatic byte units, compact sizing, borders, startup decisions, exact pixels, Bluetooth device/handle filtering.\n";
}
