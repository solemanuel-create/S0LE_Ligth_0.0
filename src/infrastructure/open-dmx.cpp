#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "open-dmx.hpp"
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

struct OpenDmx::Impl {
    using Status = ULONG;
    using Handle = void*;
    HMODULE dll = nullptr;
    Status (WINAPI *count)(DWORD*) = nullptr;
    Status (WINAPI *detail)(DWORD, DWORD*, DWORD*, DWORD*, DWORD*, void*, void*, Handle*) = nullptr;
    Status (WINAPI *openEx)(void*, DWORD, Handle*) = nullptr;
    Status (WINAPI *closeHandle)(Handle) = nullptr;
    Status (WINAPI *baud)(Handle, ULONG) = nullptr;
    Status (WINAPI *line)(Handle, UCHAR, UCHAR, UCHAR) = nullptr;
    Status (WINAPI *flow)(Handle, USHORT, UCHAR, UCHAR) = nullptr;
    Status (WINAPI *breakOn)(Handle) = nullptr;
    Status (WINAPI *breakOff)(Handle) = nullptr;
    Status (WINAPI *write)(Handle, void*, DWORD, DWORD*) = nullptr;
    Handle handle = nullptr;
    std::jthread worker;
    std::mutex mutex;
    sole::DmxFrame data{};
    std::atomic<ULONG> failure{0};
    std::string message;
    Impl() {
        dll = LoadLibraryExW(L"ftd2xx.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) { message = "Driver FTDI D2XX indisponível."; return; }
        auto bind = [&](auto& fn, const char* name) {
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(GetProcAddress(dll, name));
            return fn != nullptr;
        };
        if (!(bind(count, "FT_CreateDeviceInfoList") && bind(detail, "FT_GetDeviceInfoDetail")
            && bind(openEx, "FT_OpenEx") && bind(closeHandle, "FT_Close")
            && bind(baud, "FT_SetBaudRate") && bind(line, "FT_SetDataCharacteristics")
            && bind(flow, "FT_SetFlowControl") && bind(breakOn, "FT_SetBreakOn")
            && bind(breakOff, "FT_SetBreakOff") && bind(write, "FT_Write"))) {
            message = "Biblioteca D2XX incompleta.";
            FreeLibrary(dll); dll = nullptr;
        }
    }
    ~Impl() { if (dll) FreeLibrary(dll); }
    bool send(const sole::DmxFrame& values) {
        std::array<unsigned char, 513> packet{};
        std::copy(values.begin(), values.end(), packet.begin() + 1);
        ULONG status = breakOn(handle);
        if (status) { failure = status; return false; }
        auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(120);
        while (std::chrono::steady_clock::now() < until) {}
        status = breakOff(handle);
        if (status) { failure = status; return false; }
        until = std::chrono::steady_clock::now() + std::chrono::microseconds(20);
        while (std::chrono::steady_clock::now() < until) {}
        DWORD written = 0;
        status = write(handle, packet.data(), DWORD(packet.size()), &written);
        if (status || written != packet.size()) { failure = status ? status : 0xffff; return false; }
        return true;
    }
};
OpenDmx::OpenDmx() : impl_(std::make_unique<Impl>()) {}
OpenDmx::~OpenDmx() { close(); }
std::vector<FtdiDevice> OpenDmx::devices() {
    std::vector<FtdiDevice> out;
    auto& p = *impl_;
    if (!p.dll || p.handle) return out;
    DWORD n = 0;
    const Impl::Status countStatus = p.count(&n);
    if (countStatus) {
        p.message = "FT_CreateDeviceInfoList: " + std::to_string(countStatus);
        return out;
    }
    for (DWORD i = 0; i < n; ++i) {
        DWORD flags, type, id, location;
        char serial[16]{}, description[64]{};
        const Impl::Status detailStatus = p.detail(i, &flags, &type, &id, &location,
                                                    serial, description, nullptr);
        if (detailStatus) {
            p.message = "FT_GetDeviceInfoDetail: " + std::to_string(detailStatus);
            return {};
        }
        if (serial[0]) out.push_back({serial, description});
    }
    p.message.clear();
    return out;
}
bool OpenDmx::open(const std::string& serial) {
    close();
    auto& p = *impl_;
    if (!p.dll || serial.empty()) return false;
    p.failure = 0;
    auto status = p.openEx(const_cast<char*>(serial.c_str()), 1, &p.handle);
    if (status) { p.handle = nullptr; p.message = "FT_OpenEx: " + std::to_string(status); return false; }
    if ((status = p.baud(p.handle, 250000)) || (status = p.line(p.handle, 8, 2, 0))
        || (status = p.flow(p.handle, 0, 0, 0))) {
        p.message = "Configuração D2XX: " + std::to_string(status);
        p.closeHandle(p.handle); p.handle = nullptr; return false;
    }
    p.data = {};
    p.message.clear();
    p.worker = std::jthread([&p](std::stop_token stop) {
        constexpr auto framePeriod = std::chrono::milliseconds(25);
        auto nextFrame = std::chrono::steady_clock::now();
        while (!stop.stop_requested()) {
            sole::DmxFrame frame;
            { std::lock_guard lock(p.mutex); frame = p.data; }
            if (!p.send(frame)) break;
            nextFrame += framePeriod;
            const auto now = std::chrono::steady_clock::now();
            if (nextFrame < now) nextFrame = now;
            std::this_thread::sleep_until(nextFrame);
        }
        if (!p.failure) p.send(sole::DmxFrame{});
    });
    return true;
}
void OpenDmx::frame(const sole::DmxFrame& frame) {
    std::lock_guard lock(impl_->mutex);
    impl_->data = frame;
}
void OpenDmx::close() {
    auto& p = *impl_;
    if (p.worker.joinable()) { p.worker.request_stop(); p.worker.join(); }
    if (p.handle) { p.closeHandle(p.handle); p.handle = nullptr; }
}
std::string OpenDmx::error() const {
    auto& p = *impl_;
    return p.failure ? "Falha de transmissão D2XX: " + std::to_string(p.failure.load()) : p.message;
}
