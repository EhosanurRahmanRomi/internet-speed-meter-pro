#pragma once
#include "bluetooth_core.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <atomic>
#include <thread>

namespace np {
class BluetoothMeter {
    std::atomic<BluetoothState> state_{BluetoothState::Off};
    std::atomic<bool> stop_{false}, finished_{true};
    std::atomic<uint64_t> bytes_{0};
    std::atomic<unsigned> generation_{0};
    std::thread worker_;
    void capture();

public:
    ~BluetoothMeter();
    void start();
    void requestStop();
    void shutdown();
    BluetoothState state() const { return state_.load(); }
    uint64_t bytes() const { return bytes_.load(); }
    unsigned generation() const { return generation_.load(); }
};
}
