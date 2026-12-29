#define NOMINMAX
#include "wasapi-playback.hpp"
#include "sole/wav-waveform.hpp"
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <new>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace {
struct ComScope {
	HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	~ComScope() { if (SUCCEEDED(result)) CoUninitialize(); }
};
std::string hresultText(const char* operation, HRESULT result) {
	char code[16]{};
	sprintf_s(code, "0x%08lX", static_cast<unsigned long>(result));
	return std::string(operation) + " falhou (HRESULT " + code + ").";
}
}

WasapiPlayback::~WasapiPlayback() { stop(); }

void WasapiPlayback::play(const std::wstring& path, bool loop) {
	stop();
	{
		std::lock_guard lock(errorMutex_);
		error_.clear();
	}
	positionMs_ = 0;
	pauseRequested_ = false;
	loop_ = loop;
	status_ = Status::Starting;
	thread_ = std::jthread([this, path](std::stop_token stopToken) {
		auto fail = [&](const std::string& message) {
			std::lock_guard lock(errorMutex_);
			error_ = message;
			status_ = Status::Failed;
		};
		ComScope com;
		if (FAILED(com.result)) {
			fail(hresultText("Inicialização COM", com.result));
			return;
		}

		sole::WavWaveform formatInfo;
		std::string error;
		if (!sole::inspectWav(std::filesystem::path(path), formatInfo, error)) {
			fail(error);
			return;
		}
		if (formatInfo.channels > 2) {
			fail("A reprodução WASAPI desta etapa aceita WAV mono ou estéreo.");
			return;
		}
		std::ifstream source(path, std::ios::binary);
		if (!source) {
			fail("Não foi possível abrir o WAV para reprodução.");
			return;
		}
		source.seekg(std::streamoff(formatInfo.dataOffset), std::ios::beg);
		if (!source) {
			fail("Não foi possível acessar os dados de áudio WAV.");
			return;
		}

		ComPtr<IMMDeviceEnumerator> enumerator;
		ComPtr<IMMDevice> endpoint;
		ComPtr<IAudioClient> client;
		ComPtr<IAudioRenderClient> render;
		HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
									   IID_PPV_ARGS(enumerator.GetAddressOf()));
		if (FAILED(hr)) { fail(hresultText("Enumeração de áudio", hr)); return; }
		hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, endpoint.GetAddressOf());
		if (FAILED(hr)) { fail(hresultText("Seleção da saída de áudio padrão", hr)); return; }
		hr = endpoint->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
								reinterpret_cast<void**>(client.GetAddressOf()));
		if (FAILED(hr)) { fail(hresultText("Abertura do dispositivo de saída", hr)); return; }

		WAVEFORMATEX format{};
		format.wFormatTag = formatInfo.formatTag;
		format.nChannels = formatInfo.channels;
		format.nSamplesPerSec = formatInfo.sampleRate;
		format.wBitsPerSample = formatInfo.bitsPerSample;
		format.nBlockAlign = formatInfo.blockAlign;
		format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
		constexpr DWORD conversionFlags = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
			| AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
		hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, conversionFlags,
								1000000, 0, &format, nullptr);
		if (FAILED(hr)) { fail(hresultText("Inicialização do fluxo WASAPI", hr)); return; }

		UINT32 bufferFrames = 0;
		hr = client->GetBufferSize(&bufferFrames);
		if (FAILED(hr)) { fail(hresultText("Consulta do buffer WASAPI", hr)); return; }
		hr = client->GetService(IID_PPV_ARGS(render.GetAddressOf()));
		if (FAILED(hr)) { fail(hresultText("Abertura do buffer de reprodução", hr)); return; }

		constexpr std::uint64_t ringCapacityFrames = 16384;
		constexpr std::size_t fileReadFrames = 4096;
		const std::uint64_t totalFrames = formatInfo.dataSize / formatInfo.blockAlign;
		std::vector<BYTE> ring;
		std::vector<BYTE> fileBuffer;
		try {
			ring.resize(std::size_t(ringCapacityFrames) * formatInfo.blockAlign);
			fileBuffer.resize(fileReadFrames * formatInfo.blockAlign);
		} catch (const std::bad_alloc&) {
			fail("Memória insuficiente para iniciar o buffer de reprodução WAV.");
			return;
		}
		std::atomic<std::uint64_t> ringReadFrame{0}, ringWriteFrame{0};
		std::atomic<bool> sourceDone{false};
		std::jthread reader([&](std::stop_token readerStop) {
			std::uint64_t sourceFrame = 0;
			while (!readerStop.stop_requested() && !stopToken.stop_requested()) {
				if (pauseRequested_.load()) {
					std::this_thread::sleep_for(std::chrono::milliseconds(8));
					continue;
				}
				const auto writeFrame = ringWriteFrame.load(std::memory_order_relaxed);
				const auto readFrame = ringReadFrame.load(std::memory_order_acquire);
				const auto queuedFrames = writeFrame - readFrame;
				if (queuedFrames >= ringCapacityFrames) {
					std::this_thread::sleep_for(std::chrono::milliseconds(2));
					continue;
				}
				if (sourceFrame == totalFrames) {
					if (!loop_.load()) { sourceDone = true; return; }
					source.clear();
					source.seekg(std::streamoff(formatInfo.dataOffset), std::ios::beg);
					if (!source) { fail("Falha ao reiniciar a leitura do WAV em loop."); return; }
					sourceFrame = 0;
				}
				const auto room = ringCapacityFrames - queuedFrames;
				const auto framesToRead = std::size_t(std::min<std::uint64_t>(
					std::min<std::uint64_t>(room, fileReadFrames), totalFrames - sourceFrame));
				const auto bytesToRead = framesToRead * formatInfo.blockAlign;
				source.read(reinterpret_cast<char*>(fileBuffer.data()), std::streamsize(bytesToRead));
				const auto bytesRead = std::size_t(source.gcount());
				if (bytesRead == 0 || bytesRead % formatInfo.blockAlign != 0) {
					fail("Dados WAV truncados durante a leitura em buffer.");
					return;
				}
				const auto framesRead = bytesRead / formatInfo.blockAlign;
				const auto ringIndex = std::size_t(writeFrame % ringCapacityFrames);
				const auto firstFrames = std::min<std::size_t>(framesRead, std::size_t(ringCapacityFrames) - ringIndex);
				const auto firstBytes = firstFrames * formatInfo.blockAlign;
				std::memcpy(ring.data() + ringIndex * formatInfo.blockAlign, fileBuffer.data(), firstBytes);
				if (framesRead > firstFrames)
					std::memcpy(ring.data(), fileBuffer.data() + firstBytes,
						(framesRead - firstFrames) * formatInfo.blockAlign);
				ringWriteFrame.store(writeFrame + framesRead, std::memory_order_release);
				sourceFrame += framesRead;
			}
		});

		std::uint64_t submittedFrames = 0;
		bool started = false;
		bool paused = false;
		while (!stopToken.stop_requested()) {
			if (status_.load() == Status::Failed) break;
			if (pauseRequested_.load()) {
				if (started && !paused) {
					hr = client->Stop();
					if (FAILED(hr)) { fail(hresultText("Pausa da saída WASAPI", hr)); break; }
					paused = true;
					status_ = Status::Paused;
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(8));
				continue;
			}
			if (!started) {
				const auto queued = ringWriteFrame.load(std::memory_order_acquire)
					- ringReadFrame.load(std::memory_order_relaxed);
				if (queued < std::min<std::uint64_t>(fileReadFrames, totalFrames)
					&& !sourceDone.load()) {
					std::this_thread::sleep_for(std::chrono::milliseconds(2));
					continue;
				}
			}
			if (paused || !started) {
				hr = client->Start();
				if (FAILED(hr)) { fail(hresultText("Início da saída WASAPI", hr)); break; }
				started = true;
				paused = false;
				status_ = Status::Playing;
			}

			UINT32 padding = 0;
			hr = client->GetCurrentPadding(&padding);
			if (FAILED(hr)) { fail(hresultText("Consulta do buffer pendente", hr)); break; }
			if (padding > bufferFrames) { fail("O endpoint WASAPI informou padding inválido."); break; }
			const UINT32 available = bufferFrames - padding;
			const auto readFrame = ringReadFrame.load(std::memory_order_relaxed);
			const auto writeFrame = ringWriteFrame.load(std::memory_order_acquire);
			const auto queuedFrames = writeFrame - readFrame;
			if (available == 0 || queuedFrames == 0) {
				if (sourceDone.load() && queuedFrames == 0 && padding == 0) {
					hr = client->Stop();
					if (FAILED(hr)) { fail(hresultText("Parada ao fim do WAV", hr)); break; }
					positionMs_ = formatInfo.durationMs;
					status_ = Status::Completed;
					return;
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(2));
				continue;
			}
			const UINT32 frames = UINT32(std::min<std::uint64_t>(available, queuedFrames));
			BYTE* destination = nullptr;
			hr = render->GetBuffer(frames, &destination);
			if (FAILED(hr)) { fail(hresultText("Reserva de buffer para reprodução", hr)); break; }
			const auto ringIndex = std::size_t(readFrame % ringCapacityFrames);
			const auto firstFrames = std::min<std::size_t>(frames, std::size_t(ringCapacityFrames) - ringIndex);
			const auto firstBytes = firstFrames * formatInfo.blockAlign;
			std::memcpy(destination, ring.data() + ringIndex * formatInfo.blockAlign, firstBytes);
			if (frames > firstFrames)
				std::memcpy(destination + firstBytes, ring.data(),
					(std::size_t(frames) - firstFrames) * formatInfo.blockAlign);
			hr = render->ReleaseBuffer(frames, 0);
			if (FAILED(hr)) { fail(hresultText("Envio do buffer de áudio", hr)); break; }
			ringReadFrame.store(readFrame + frames, std::memory_order_release);
			submittedFrames += frames;
			const auto queuedAfterWrite = std::uint64_t(padding) + frames;
			const auto audibleFrames = submittedFrames > queuedAfterWrite
				? submittedFrames - queuedAfterWrite : 0;
			const auto positionFrames = loop_.load() ? audibleFrames % totalFrames
													 : std::min(audibleFrames, totalFrames);
			positionMs_ = (positionFrames * 1000) / formatInfo.sampleRate;
		}
		if (started) client->Stop();
		status_ = stopToken.stop_requested() ? Status::Stopped : status_.load();
	});
}

void WasapiPlayback::pause() noexcept { pauseRequested_ = true; }
void WasapiPlayback::resume() noexcept { pauseRequested_ = false; }

void WasapiPlayback::stop() {
	if (thread_.joinable()) {
		thread_.request_stop();
		thread_.join();
	}
	pauseRequested_ = false;
	positionMs_ = 0;
	status_ = Status::Stopped;
}

std::string WasapiPlayback::error() const {
	std::lock_guard lock(errorMutex_);
	return error_;
}
