#pragma once
#include "sole/audio-bands.hpp"
#include <atomic>
#include <string>
#include <thread>
#include <vector>

struct AudioEndpoint { std::wstring id, name; bool loopback = false; };
std::vector<AudioEndpoint> audioInputs();

class AudioCapture {
public:
    ~AudioCapture();
    void start(const std::wstring& endpoint, bool loopback = false);
    void stop();
    void setConfig(const sole::AudioBandsConfig& config) noexcept { config_ = config; }
    sole::AudioBandsConfig config() const noexcept { return config_; }
    sole::BandLevels levels() const;
    bool running() const { return running_.load(); }
    long error() const { return error_.load(); }
private:
    std::jthread thread_;
    std::atomic<float> low_{0}, mid_{0}, high_{0};
    std::atomic<bool> running_{false};
    std::atomic<long> error_{0};
    sole::AudioBandsConfig config_{};
};
