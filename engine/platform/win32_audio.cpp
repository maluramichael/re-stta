// Win32-Ton über waveOut (winmm, ab Windows 95, auch XP). Ein eigener Thread füllt vier Puffer im Umlauf:
// waveOut meldet fertige Puffer über ein Ereignis (CALLBACK_EVENT), der Thread holt neue Samples vom Rückruf.
#include "platform/platform.h"

#include "core/log.h"

#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <atomic>
#include <vector>

#pragma comment(lib, "winmm.lib")

namespace restta::platform {

struct AudioDevice::Impl {
    static constexpr int kBuffers = 4;
    HWAVEOUT wave = nullptr;
    HANDLE event = nullptr;
    HANDLE thread = nullptr;
    std::atomic<bool> stop{false};
    std::atomic<bool> paused{false};
    AudioSpec spec;
    AudioCallback callback;
    WAVEHDR headers[kBuffers] = {};
    std::vector<int16_t> samples[kBuffers];

    void fill(int i) {
        int16_t* out = samples[i].data();
        if (paused.load() || !callback) {
            std::fill(samples[i].begin(), samples[i].end(), int16_t{0});
        } else {
            callback(out, spec.buffer_frames);
        }
        WAVEHDR& h = headers[i];
        h.dwFlags &= ~WHDR_DONE;
        waveOutWrite(wave, &h, sizeof h);
    }

    static DWORD WINAPI thread_main(void* arg) {
        auto* self = static_cast<Impl*>(arg);
        // Ton hat Vorrang vor dem Spielthread, sonst knackt es bei Ladepausen.
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
        for (int i = 0; i < kBuffers; ++i) self->fill(i);
        while (!self->stop.load()) {
            WaitForSingleObject(self->event, 100);
            for (int i = 0; i < kBuffers && !self->stop.load(); ++i) {
                if (self->headers[i].dwFlags & WHDR_DONE) self->fill(i);
            }
        }
        return 0;
    }
};

AudioDevice::AudioDevice() : impl_(std::make_unique<Impl>()) {}
AudioDevice::~AudioDevice() {
    close();
}

bool AudioDevice::open(const AudioSpec& wanted, AudioCallback callback) {
    close();
    Impl& a = *impl_;
    a.spec = wanted;
    if (a.spec.channels < 1 || a.spec.channels > 2) a.spec.channels = 2;
    if (a.spec.buffer_frames < 64) a.spec.buffer_frames = 64;
    a.callback = std::move(callback);
    a.stop = false;

    WAVEFORMATEX fmt = {};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = static_cast<WORD>(a.spec.channels);
    fmt.nSamplesPerSec = static_cast<DWORD>(a.spec.rate);
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = static_cast<WORD>(fmt.nChannels * 2);
    fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;

    a.event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    const MMRESULT r = waveOutOpen(&a.wave, WAVE_MAPPER, &fmt, reinterpret_cast<DWORD_PTR>(a.event), 0, CALLBACK_EVENT);
    if (r != MMSYSERR_NOERROR) {
        log::warn("Ton: waveOutOpen Fehler %u (%d Hz, %d Kanäle), weiter ohne Ton", r, a.spec.rate, a.spec.channels);
        a.wave = nullptr;
        close();
        return false;
    }
    for (int i = 0; i < Impl::kBuffers; ++i) {
        a.samples[i].assign(static_cast<size_t>(a.spec.buffer_frames * a.spec.channels), 0);
        WAVEHDR& h = a.headers[i];
        h = {};
        h.lpData = reinterpret_cast<LPSTR>(a.samples[i].data());
        h.dwBufferLength = static_cast<DWORD>(a.samples[i].size() * sizeof(int16_t));
        waveOutPrepareHeader(a.wave, &h, sizeof h);
    }
    a.thread = CreateThread(nullptr, 0, &Impl::thread_main, &a, 0, nullptr);
    if (!a.thread) {
        log::warn("Ton: CreateThread Fehler %lu", GetLastError());
        close();
        return false;
    }
    log::info("Ton: waveOut %d Hz, %d Kanäle, %d Frames je Puffer", a.spec.rate, a.spec.channels, a.spec.buffer_frames);
    return true;
}

void AudioDevice::close() {
    Impl& a = *impl_;
    a.stop = true;
    if (a.thread) {
        SetEvent(a.event);
        WaitForSingleObject(a.thread, INFINITE);
        CloseHandle(a.thread);
        a.thread = nullptr;
    }
    if (a.wave) {
        waveOutReset(a.wave);
        for (WAVEHDR& h : a.headers) {
            if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(a.wave, &h, sizeof h);
        }
        waveOutClose(a.wave);
        a.wave = nullptr;
    }
    if (a.event) {
        CloseHandle(a.event);
        a.event = nullptr;
    }
    a.callback = nullptr;
}

bool AudioDevice::is_open() const {
    return impl_->wave != nullptr;
}
AudioSpec AudioDevice::spec() const {
    return impl_->spec;
}
void AudioDevice::set_paused(bool paused) {
    impl_->paused = paused;
}

}  // namespace restta::platform
