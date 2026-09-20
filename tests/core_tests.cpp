#include "../src/core.h"
#include "../src/widget_model.h"
#include <cassert>
#include <iostream>
int main() {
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
    std::cout
        << "All core tests passed: rates, resets, reconnects, gaps, adapter changes, units, billing "
           "cycles, CSV validation, automatic byte units, compact sizing, borders, startup decisions.\n";
}
