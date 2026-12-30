#include "midi-input.hpp"

bool MidiInput::open(UINT deviceId, std::wstring& error) {
	close();
	writeIndex_.store(0, std::memory_order_relaxed);
	readIndex_.store(0, std::memory_order_relaxed);
	dropped_.store(0, std::memory_order_relaxed);
	MMRESULT result = midiInOpen(&handle_, deviceId,
		reinterpret_cast<DWORD_PTR>(&MidiInput::callback),
		reinterpret_cast<DWORD_PTR>(this), CALLBACK_FUNCTION);
	if (result != MMSYSERR_NOERROR) {
		handle_ = nullptr;
		error = L"midiInOpen falhou (MMRESULT " + std::to_wstring(result) + L").";
		return false;
	}
	result = midiInStart(handle_);
	if (result != MMSYSERR_NOERROR) {
		midiInClose(handle_);
		handle_ = nullptr;
		error = L"midiInStart falhou (MMRESULT " + std::to_wstring(result) + L").";
		return false;
	}
	error.clear();
	return true;
}

void MidiInput::close() noexcept {
	if (!handle_) return;
	midiInStop(handle_);
	midiInReset(handle_);
	midiInClose(handle_);
	handle_ = nullptr;
}

std::vector<DWORD> MidiInput::takeMessages() {
	std::vector<DWORD> result;
	unsigned read = readIndex_.load(std::memory_order_relaxed);
	const unsigned write = writeIndex_.load(std::memory_order_acquire);
	result.reserve(write - read);
	while (read != write) {
		result.push_back(messages_[read % queueCapacity]);
		++read;
	}
	readIndex_.store(read, std::memory_order_release);
	return result;
}

void CALLBACK MidiInput::callback(HMIDIIN, UINT message, DWORD_PTR instance,
								  DWORD_PTR param1, DWORD_PTR) noexcept {
	if (message != MIM_DATA || !instance) return;
	reinterpret_cast<MidiInput*>(instance)->enqueue(static_cast<DWORD>(param1));
}

void MidiInput::enqueue(DWORD message) noexcept {
	const unsigned write = writeIndex_.load(std::memory_order_relaxed);
	const unsigned read = readIndex_.load(std::memory_order_acquire);
	if (write - read >= queueCapacity) {
		dropped_.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	messages_[write % queueCapacity] = message;
	writeIndex_.store(write + 1, std::memory_order_release);
}
