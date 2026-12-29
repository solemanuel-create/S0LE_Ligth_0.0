#define NOMINMAX
#include "wasapi-capture.hpp"
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>

using Microsoft::WRL::ComPtr;
namespace {
struct ComScope {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~ComScope() { if (SUCCEEDED(hr)) CoUninitialize(); }
};
HRESULT enumerator(ComPtr<IMMDeviceEnumerator>& e) {
    return CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                            IID_PPV_ARGS(e.GetAddressOf()));
}
float sampleAt(const BYTE* p, unsigned bits, bool floating) {
    if (floating && bits == 32) { float v; std::memcpy(&v, p, 4); return v; }
    if (bits == 16) { short v; std::memcpy(&v, p, 2); return v / 32768.0f; }
    if (bits == 24) {
        int v = int(p[0]) | (int(p[1]) << 8) | (int(p[2]) << 16);
        if (v & 0x800000) v -= 0x1000000;
        return v / 8388608.0f;
    }
    if (bits == 32) { int v; std::memcpy(&v, p, 4); return v / 2147483648.0f; }
    return 0;
}
}

std::vector<AudioEndpoint> audioInputs() {
    ComScope com;
    std::vector<AudioEndpoint> result;
    ComPtr<IMMDeviceEnumerator> e;
    if (FAILED(enumerator(e))) return result;
    for (auto direction : {eCapture, eRender}) {
    ComPtr<IMMDeviceCollection> devices;
    if (FAILED(e->EnumAudioEndpoints(direction, DEVICE_STATE_ACTIVE, devices.GetAddressOf()))) continue;
    UINT count = 0;
    if (FAILED(devices->GetCount(&count))) return result;
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IMMDevice> device;
        LPWSTR id = nullptr;
        if (FAILED(devices->Item(i, device.GetAddressOf())) || FAILED(device->GetId(&id))) continue;
        AudioEndpoint endpoint{id, id, direction == eRender};
        CoTaskMemFree(id);
        ComPtr<IPropertyStore> props;
        PROPVARIANT name;
        PropVariantInit(&name);
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, props.GetAddressOf()))
            && SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &name))
            && name.vt == VT_LPWSTR && name.pwszVal) endpoint.name = name.pwszVal;
        PropVariantClear(&name);
        result.push_back(std::move(endpoint));
    }
    }
    return result;
}

AudioCapture::~AudioCapture() { stop(); }
void AudioCapture::stop() {
    if (thread_.joinable()) { thread_.request_stop(); thread_.join(); }
    running_ = false; low_ = 0; mid_ = 0; high_ = 0;
}
sole::BandLevels AudioCapture::levels() const { return {low_.load(), mid_.load(), high_.load()}; }
void AudioCapture::start(const std::wstring& endpoint, bool loopback) {
    stop();
    error_ = 0;
    running_ = true;
    thread_ = std::jthread([this, endpoint, loopback](std::stop_token stop) {
        auto capture = [&]() -> HRESULT {
            ComScope com;
            if (FAILED(com.hr)) return com.hr;
            ComPtr<IMMDeviceEnumerator> e;
            ComPtr<IMMDevice> device;
            ComPtr<IAudioClient> client;
            ComPtr<IAudioCaptureClient> input;
            HRESULT hr = enumerator(e);
            if (FAILED(hr)) return hr;
            if (FAILED(hr = e->GetDevice(endpoint.c_str(), device.GetAddressOf()))) return hr;
            if (FAILED(hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                             reinterpret_cast<void**>(client.GetAddressOf())))) return hr;
            WAVEFORMATEX* raw = nullptr;
            if (FAILED(hr = client->GetMixFormat(&raw))) return hr;
            struct FormatGuard { WAVEFORMATEX* p; ~FormatGuard() { CoTaskMemFree(p); } } format{raw};
            unsigned tag = raw->wFormatTag;
            if (tag == WAVE_FORMAT_EXTENSIBLE && raw->cbSize >= 22)
                tag = reinterpret_cast<WAVEFORMATEXTENSIBLE*>(raw)->SubFormat.Data1;
            bool floating = tag == WAVE_FORMAT_IEEE_FLOAT;
            unsigned bits = raw->wBitsPerSample, channels = raw->nChannels;
            if ((!floating && tag != WAVE_FORMAT_PCM) || (floating && bits != 32)
                || (!floating && bits != 16 && bits != 24 && bits != 32)
                || !channels || raw->nBlockAlign < channels * (bits / 8))
                return AUDCLNT_E_UNSUPPORTED_FORMAT;
            if (FAILED(hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                    loopback ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0, 1000000, 0, raw, nullptr))) return hr;
            if (FAILED(hr = client->GetService(IID_PPV_ARGS(input.GetAddressOf())))) return hr;
            if (FAILED(hr = client->Start())) return hr;
            sole::AudioBands analyzer;
            analyzer.setConfig(config_);
            std::array<float, 256> mono{};
            while (!stop.stop_requested()) {
                UINT available = 0;
                if (FAILED(hr = input->GetNextPacketSize(&available))) break;
                while (available && !stop.stop_requested()) {
                    BYTE* data = nullptr;
                    UINT frames = 0;
                    DWORD flags = 0;
                    if (FAILED(hr = input->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) break;
                    for (UINT offset = 0; offset < frames;) {
                        UINT n = std::min<UINT>(unsigned(mono.size()), frames - offset);
                        for (UINT i = 0; i < n; ++i) {
                            float sum = 0;
                            if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT) && data) {
                                const BYTE* frame = data + (offset + i) * raw->nBlockAlign;
                                for (unsigned c = 0; c < channels; ++c)
                                    sum += sampleAt(frame + c * (bits / 8), bits, floating);
                            }
                            mono[i] = sum / channels;
                        }
                        auto levels = analyzer.process(std::span<const float>(mono.data(), n), raw->nSamplesPerSec);
                        low_ = levels.low; mid_ = levels.mid; high_ = levels.high;
                        offset += n;
                    }
                    if (FAILED(hr = input->ReleaseBuffer(frames))) break;
                    if (FAILED(hr = input->GetNextPacketSize(&available))) break;
                }
                if (FAILED(hr)) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
            }
            client->Stop();
            return hr;
        };
        HRESULT hr = capture();
        if (FAILED(hr)) error_ = hr;
        running_ = false;
        low_ = 0; mid_ = 0; high_ = 0;
    });
}
