#include "bluetooth_win.h"
#include <setupapi.h>
#include <shlobj.h>
#include <regex>
#include <set>
#include <string>

namespace {
struct Handle {
    HANDLE value = nullptr;
    Handle() = default;
    explicit Handle(HANDLE handle) : value(handle) {}
    ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
    void close() {
        if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value);
        value = nullptr;
    }
};

std::wstring usbPcapPath() {
    wchar_t root[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILES, nullptr, SHGFP_TYPE_CURRENT, root)))
        return {};
    return std::wstring(root) + L"\\USBPcap\\USBPcapCMD.exe";
}

class Child {
    Handle read_, process_;
public:
    bool start(const std::wstring &exe, const std::wstring &args) {
        SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
        Handle write, null(CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, 0, nullptr));
        if (null.value == INVALID_HANDLE_VALUE || !CreatePipe(&read_.value, &write.value, &security, 0) ||
            !SetHandleInformation(read_.value, HANDLE_FLAG_INHERIT, 0))
            return false;
        std::wstring command = L"\"" + exe + L"\" " + args;
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = nullptr;
        startup.hStdError = null.value;
        startup.hStdOutput = write.value;
        PROCESS_INFORMATION info{};
        if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                            nullptr, nullptr, &startup, &info))
            return false;
        CloseHandle(info.hThread);
        process_.value = info.hProcess;
        return true;
    }
    bool read(const std::atomic<bool> &cancel, ULONGLONG deadline, std::vector<uint8_t> &out) {
        for (; !cancel.load() && GetTickCount64() < deadline; Sleep(35)) {
            DWORD available = 0;
            if (!PeekNamedPipe(read_.value, nullptr, 0, nullptr, &available, nullptr))
                return false;
            if (available) {
                uint8_t buffer[16384];
                DWORD size = 0;
                if (!ReadFile(read_.value, buffer, std::min<DWORD>(available, sizeof(buffer)), &size, nullptr))
                    return false;
                out.insert(out.end(), buffer, buffer + size);
                return true;
            }
            if (WaitForSingleObject(process_.value, 0) != WAIT_TIMEOUT)
                return false;
        }
        return false;
    }
    ~Child() {
        // Close the pipe first so USBPcap's own worker can leave when its reader goes away.
        read_.close();
        if (process_.value && WaitForSingleObject(process_.value, 200) == WAIT_TIMEOUT) {
            TerminateProcess(process_.value, 0);
            WaitForSingleObject(process_.value, 500);
        }
    }
};

std::string commandOutput(const std::wstring &exe, const std::wstring &args, const std::atomic<bool> &cancel) {
    Child child;
    std::vector<uint8_t> output;
    if (!child.start(exe, args))
        return {};
    auto deadline = GetTickCount64() + 2500;
    while (output.size() < 131072 && child.read(cancel, deadline, output)) {}
    return std::string(output.begin(), output.end());
}

std::wstring widenAscii(const std::string &s) {
    return {s.begin(), s.end()};
}
bool findRadio(const std::wstring &exe, const std::atomic<bool> &cancel, std::wstring &hub, int &device,
               bool &driverReady) {
    std::string interfaces = commandOutput(exe, L"--extcap-interfaces", cancel);
    // Accept only device paths returned by USBPcap, and only a unique Bluetooth radio.
    const std::regex path(R"(interface \{value=(\\\\\.\\USBPcap[0-9]+)\})");
    const std::regex row(R"(\{value=([0-9]{1,3})\}\{display=([^}]*)\}\{enabled=true\})");
    std::set<std::pair<std::wstring, int>> radios;
    for (auto it = std::sregex_iterator(interfaces.begin(), interfaces.end(), path);
         it != std::sregex_iterator() && !cancel.load(); ++it) {
        driverReady = true;
        const auto candidate = widenAscii((*it)[1].str());
        const auto config = commandOutput(exe, L"--extcap-config --extcap-interface \"" + candidate + L"\"", cancel);
        for (auto match = std::sregex_iterator(config.begin(), config.end(), row);
             match != std::sregex_iterator(); ++match) {
            auto label = (*match)[2].str();
            for (char &c : label)
                if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
            if (label.find("bluetooth adapter") == std::string::npos &&
                label.find("wireless bluetooth") == std::string::npos &&
                label.find("bluetooth radio") == std::string::npos)
                continue;
            int address = std::stoi((*match)[1].str());
            if (address > 0 && address <= 127)
                radios.emplace(candidate, address);
        }
    }
    if (radios.size() != 1)
        return false;
    hub = radios.begin()->first;
    device = radios.begin()->second;
    return true;
}

bool findHeadset(np::BluetoothAddress &address) {
    const GUID bluetoothClass{0xe0cbf06c, 0xcd8b, 0x4647, {0xbb, 0x8a, 0x26, 0x3b, 0x43, 0xf0, 0xf9, 0x74}};
    HDEVINFO devices = SetupDiGetClassDevsW(&bluetoothClass, nullptr, nullptr, DIGCF_PRESENT);
    if (devices == INVALID_HANDLE_VALUE)
        return false;
    std::set<np::BluetoothAddress> addresses;
    for (DWORD i = 0;; ++i) {
        SP_DEVINFO_DATA item{};
        item.cbSize = sizeof(item);
        if (!SetupDiEnumDeviceInfo(devices, i, &item))
            break;
        wchar_t name[256]{}, id[512]{};
        if (!SetupDiGetDeviceRegistryPropertyW(devices, &item, SPDRP_FRIENDLYNAME, nullptr,
                    reinterpret_cast<BYTE *>(name), sizeof(name), nullptr) ||
            wcscmp(name, L"WH-1000XM6") != 0 ||
            !SetupDiGetDeviceInstanceIdW(devices, &item, id, DWORD(std::size(id)), nullptr))
            continue;
        const std::wstring candidate = id;
        const std::wstring prefix = L"BTHENUM\\DEV_";
        if (candidate.compare(0, prefix.size(), prefix) != 0 ||
            candidate.size() <= prefix.size() + 12 || candidate[prefix.size() + 12] != L'\\')
            continue;
        np::BluetoothAddress mac{};
        bool valid = true;
        for (size_t j = 0; j < 6; ++j) {
            const auto part = candidate.substr(prefix.size() + (5 - j) * 2, 2);
            if (part.find_first_not_of(L"0123456789ABCDEFabcdef") != std::wstring::npos) {
                valid = false;
                break;
            }
            mac[j] = uint8_t(wcstoul(part.c_str(), nullptr, 16));
        }
        if (valid)
            addresses.insert(mac);
    }
    SetupDiDestroyDeviceInfoList(devices);
    if (addresses.size() != 1)
        return false;
    address = *addresses.begin();
    return true;
}
} // namespace

void np::BluetoothMeter::start() {
    const auto current = state();
    if (current == BluetoothState::Starting || current == BluetoothState::Live ||
        current == BluetoothState::Reconnect)
        return;
    if (worker_.joinable()) {
        if (finished_.load())
            worker_.join(); // An error is published after the capture worker's handles are closed.
        else
            return;
    }
    stop_.store(false);
    finished_.store(false);
    bytes_.store(0);
    ++generation_;
    state_.store(BluetoothState::Starting);
    try {
        worker_ = std::thread([this] {
            try { capture(); }
            catch (...) { state_.store(stop_.exchange(false) ? BluetoothState::Off : BluetoothState::Failed); }
            finished_.store(true);
        });
    } catch (...) {
        finished_.store(true);
        state_.store(BluetoothState::Failed);
    }
}
void np::BluetoothMeter::requestStop() {
    stop_.store(true);
    state_.store(BluetoothState::Off);
}
void np::BluetoothMeter::shutdown() {
    requestStop();
    if (worker_.joinable())
        worker_.join();
}
np::BluetoothMeter::~BluetoothMeter() { shutdown(); }

void np::BluetoothMeter::capture() {
    auto attempt = [&]() {
        const auto exe = usbPcapPath();
        if (exe.empty() || GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES)
            return BluetoothState::NoDriver;
        std::wstring hub;
        int device = 0;
        bool driverReady = false;
        if (!findRadio(exe, stop_, hub, device, driverReady))
            return driverReady ? BluetoothState::NoAdapter : BluetoothState::NoDriver;
        BluetoothAddress address{};
        if (!findHeadset(address))
            return BluetoothState::NoHeadset;
        Child child;
        if (!child.start(exe, L"-d \"" + hub + L"\" -o - --devices " + std::to_wstring(device) + L" -s 8192"))
            return BluetoothState::Failed;
        std::vector<uint8_t> pending;
        auto deadline = GetTickCount64() + 35000; // Give the USBPcap UAC prompt time to be approved.
        while (pending.size() < 24 && child.read(stop_, deadline, pending)) {}
        if (pending.size() < 24 || (little32(pending.data()) != 0xa1b2c3d4 &&
                                     little32(pending.data()) != 0xa1b23c4d) ||
            little32(pending.data() + 20) != 249)
            return BluetoothState::Failed;
        pending.erase(pending.begin(), pending.begin() + 24);
        BluetoothTraffic traffic(address, unsigned(device));
        state_.store(BluetoothState::Reconnect);
        while (!stop_.load()) {
            size_t used = 0;
            while (pending.size() - used >= 16) {
                const auto *packet = pending.data() + used;
                size_t length = little32(packet + 8);
                if (length > 65535)
                    return BluetoothState::Failed;
                if (pending.size() - used < length + 16)
                    break;
                bool connected = traffic.connected();
                uint64_t increment = traffic.accept(packet + 16, length);
                if (traffic.connected() != connected) {
                    bytes_.store(0);
                    ++generation_;
                    state_.store(traffic.connected() ? BluetoothState::Live : BluetoothState::Reconnect);
                }
                if (increment)
                    bytes_ += increment;
                used += length + 16;
            }
            pending.erase(pending.begin(), pending.begin() + used);
            if (!child.read(stop_, ULONGLONG(-1), pending))
                break;
        }
        return BluetoothState::Failed;
    };
    const auto outcome = attempt();
    // A stopped worker may be joined or restarted without retaining a USBPcap process.
    if (stop_.exchange(false))
        state_.store(BluetoothState::Off);
    else
        state_.store(outcome);
}
