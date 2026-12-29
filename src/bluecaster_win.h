#pragma once
#include "bluecaster.h"
#include <atomic>
#include <mutex>
#include <thread>

namespace np {
class BlueCasterMeter {
    std::atomic<bool> stopping_{false};
    std::thread worker_;
    mutable std::mutex lock_;
    BlueReading reading_;
    void listen();
    void publish(const BlueReading &r) {
        std::lock_guard<std::mutex> guard(lock_);
        reading_ = r;
    }
public:
    ~BlueCasterMeter() { stop(); }
    void start();
    void stop();
    BlueReading read() const {
        std::lock_guard<std::mutex> guard(lock_);
        return reading_;
    }
};
} // namespace np
