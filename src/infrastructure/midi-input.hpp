#pragma once

#include <Windows.h>
#include <mmsystem.h>
#include <array>
#include <atomic>
#include <string>
#include <vector>

class MidiInput {
public:
	MidiInput() = default;
	MidiInput(const MidiInput&) = delete;
	MidiInput& operator=(const MidiInput&) = delete;
	~MidiInput() { close(); }

	bool open(UINT deviceId, std::wstring& error);
	void close() noexcept;
	bool isOpen() const noexcept { return handle_ != nullptr; }
	std::vector<DWORD> takeMessages();

private:
	static constexpr unsigned queueCapacity = 256;
	HMIDIIN handle_ = nullptr;
	std::array<DWORD, queueCapacity> messages_{};
	std::atomic_uint writeIndex_{0};
	std::atomic_uint readIndex_{0};
	std::atomic_uint dropped_{0};

	static void CALLBACK callback(HMIDIIN, UINT message, DWORD_PTR instance,
								  DWORD_PTR param1, DWORD_PTR) noexcept;
	void enqueue(DWORD message) noexcept;
};
