// Sound output of the engine on anvil: DirectSound on Windows, SDL elsewhere. Without a device and in background mode
// anvil keeps asking for samples at the pace of the clock, so the mixer runs as with output.
#include "platform/platform.h"

#ifdef _WIN32
#include "re/win32/audio_output.h"
#else
#include "re/sdl/audio_output.h"
#endif

namespace restta::platform {

namespace {

#ifdef _WIN32
using Output = re::win32::AudioOutput;
#else
using Output = re::sdl::AudioOutput;
#endif

constexpr int kBufferFrames = 1024;
constexpr int kBuffersAhead = 4;  // as much as the waveOut output of this engine queued before

}  // namespace

struct AudioDevice::Impl {
    std::unique_ptr<Output> output;
    AudioSpec spec;
};

AudioDevice::AudioDevice() : impl_(std::make_unique<Impl>()) {}
AudioDevice::~AudioDevice() {
    close();
}

bool AudioDevice::open(const AudioSpec& wanted, AudioCallback callback) {
    close();
    if (wanted.channels != 2 || wanted.rate <= 0 || !callback) return false;
    const re::AudioOutputOptions options{"RESTTA_BACKGROUND", re::Silence::InBackground,
                                         kBuffersAhead * kBufferFrames * 1000 / wanted.rate};
    impl_->output = std::make_unique<Output>(
        static_cast<uint32_t>(wanted.rate),
        [cb = std::move(callback)](int16_t* out, size_t frames) { cb(out, static_cast<int>(frames)); }, options);
    impl_->spec = {wanted.rate, 2, kBufferFrames};
    return true;
}

void AudioDevice::close() {
    impl_->output.reset();
}

bool AudioDevice::is_open() const {
    return impl_->output != nullptr;
}
bool AudioDevice::has_output() const {
    return impl_->output && impl_->output->has_output();
}
uint32_t AudioDevice::underruns() const {
    return impl_->output ? impl_->output->underruns() : 0;
}
AudioSpec AudioDevice::spec() const {
    return impl_->spec;
}

}  // namespace restta::platform
