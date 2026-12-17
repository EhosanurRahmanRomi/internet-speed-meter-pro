#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace np {
enum class BluetoothState { Off, Manual, Starting, NoDriver, NoAdapter, NoHeadset, Reconnect, Live, Failed };

using BluetoothAddress = std::array<uint8_t, 6>; // Bluetooth HCI byte order.

inline uint16_t little16(const uint8_t *p) {
    return uint16_t(p[0]) | uint16_t(p[1] << 8);
}
inline uint32_t little32(const uint8_t *p) {
    return uint32_t(little16(p)) | (uint32_t(little16(p + 2)) << 16);
}

// USBPcap provides one record per USB transfer. Count outgoing HCI ACL data only
// after a Classic Connection Complete event identifies the chosen headset.
class BluetoothTraffic {
    BluetoothAddress address_;
    unsigned device_;
    int handle_ = -1;
    std::vector<uint8_t> events_, acl_;

    void events(const uint8_t *p, size_t n) {
        events_.insert(events_.end(), p, p + n);
        size_t used = 0;
        while (events_.size() - used >= 2) {
            const auto *event = events_.data() + used;
            size_t length = event[1];
            if (events_.size() - used < length + 2)
                break;
            const auto *params = event + 2;
            if (event[0] == 3 && length == 11 && params[0] == 0 && params[9] == 1) {
                int handle = little16(params + 1) & 0xfff;
                if (std::equal(address_.begin(), address_.end(), params + 3))
                    handle_ = handle;
                else if (handle_ == handle)
                    handle_ = -1;
            } else if (event[0] == 5 && length == 4 && params[0] == 0 &&
                       (little16(params + 1) & 0xfff) == handle_) {
                handle_ = -1;
            }
            used += length + 2;
        }
        events_.erase(events_.begin(), events_.begin() + used);
    }
    uint64_t outgoing(const uint8_t *p, size_t n) {
        acl_.insert(acl_.end(), p, p + n);
        size_t used = 0;
        uint64_t bytes = 0;
        while (acl_.size() - used >= 4) {
            const auto *packet = acl_.data() + used;
            size_t length = little16(packet + 2);
            if (acl_.size() - used < length + 4)
                break;
            if ((little16(packet) & 0xfff) == handle_)
                bytes += length;
            used += length + 4;
        }
        acl_.erase(acl_.begin(), acl_.begin() + used);
        return bytes;
    }

public:
    BluetoothTraffic(BluetoothAddress address, unsigned device) : address_(address), device_(device) {}
    bool connected() const { return handle_ >= 0; }
    uint64_t accept(const uint8_t *p, size_t n) {
        if (n < 27 || little16(p + 19) != device_)
            return 0;
        size_t header = little16(p), length = little32(p + 23);
        if (header < 27 || header > n || !length || length > n - header)
            return 0;
        uint8_t info = p[16], endpoint = p[21], transfer = p[22];
        if (transfer == 1 && (endpoint & 0x80) && (info & 1))
            events(p + header, length);
        else if (transfer == 3 && endpoint && endpoint < 0x80 && !(info & 1))
            return outgoing(p + header, length);
        return 0;
    }
};
} // namespace np
