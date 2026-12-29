#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

class WasapiPlayback {
public:
	enum class Status { Stopped, Starting, Playing, Paused, Completed, Failed };
	~WasapiPlayback();
	void play(const std::wstring& path, bool loop);
	void pause() noexcept;
	void resume() noexcept;
	void stop();
	void setLoop(bool loop) noexcept { loop_ = loop; }
	Status status() const noexcept { return status_.load(); }
	std::uint64_t positionMs() const noexcept { return positionMs_.load(); }
	std::string error() const;
private:
	std::jthread thread_;
	std::atomic<Status> status_{Status::Stopped};
	std::atomic<bool> pauseRequested_{false};
	std::atomic<bool> loop_{false};
	std::atomic<std::uint64_t> positionMs_{0};
	mutable std::mutex errorMutex_;
	std::string error_;
};
