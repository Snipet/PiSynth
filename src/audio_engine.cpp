#include "audio_engine.h"

#include <alsa/asoundlib.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
constexpr unsigned int kChannels = 1;
constexpr snd_pcm_uframes_t kPeriodFrames = 256;
constexpr unsigned int kLatencyUs = 50000;
constexpr double kTwoPi = 6.283185307179586476925286766559;
constexpr float kMinFrequency = 1.0f;
constexpr float kMaxFrequency = 20000.0f;
constexpr double kAmplitude = 0.3 * 32767.0;
}

AudioEngine::AudioEngine(std::string device, unsigned int sample_rate, float initial_frequency)
    : device_(std::move(device)),
      sample_rate_(sample_rate),
      frequency_(initial_frequency),
      running_(false) {}

AudioEngine::~AudioEngine() {
    stop();
}

void AudioEngine::start() {
    if (running_.exchange(true)) return;

    int err = snd_pcm_open(&pcm_, device_.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
        running_ = false;
        throw std::runtime_error(std::string("snd_pcm_open(\"") + device_ + "\") failed: " + snd_strerror(err));
    }

    err = snd_pcm_set_params(pcm_,
                             SND_PCM_FORMAT_S16_LE,
                             SND_PCM_ACCESS_RW_INTERLEAVED,
                             kChannels,
                             sample_rate_,
                             1,
                             kLatencyUs);
    if (err < 0) {
        snd_pcm_close(pcm_);
        pcm_ = nullptr;
        running_ = false;
        throw std::runtime_error(std::string("snd_pcm_set_params failed: ") + snd_strerror(err));
    }

    thread_ = std::thread(&AudioEngine::run, this);
}

void AudioEngine::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    if (pcm_) {
        snd_pcm_drain(pcm_);
        snd_pcm_close(pcm_);
        pcm_ = nullptr;
    }
}

void AudioEngine::set_frequency(float hz) {
    if (hz < kMinFrequency) hz = kMinFrequency;
    if (hz > kMaxFrequency) hz = kMaxFrequency;
    frequency_.store(hz, std::memory_order_relaxed);
}

float AudioEngine::frequency() const {
    return frequency_.load(std::memory_order_relaxed);
}

void AudioEngine::run() {
    std::vector<int16_t> buffer(kPeriodFrames * kChannels);
    double phase = 0.0;

    while (running_.load(std::memory_order_relaxed)) {
        const double freq = frequency_.load(std::memory_order_relaxed);
        const double phase_increment = kTwoPi * freq / static_cast<double>(sample_rate_);

        for (snd_pcm_uframes_t i = 0; i < kPeriodFrames; ++i) {
            const int16_t sample = static_cast<int16_t>(kAmplitude * std::sin(phase));
            for (unsigned int c = 0; c < kChannels; ++c) {
                buffer[i * kChannels + c] = sample;
            }
            phase += phase_increment;
            if (phase >= kTwoPi) phase -= kTwoPi;
        }

        snd_pcm_sframes_t written = snd_pcm_writei(pcm_, buffer.data(), kPeriodFrames);
        if (written < 0) {
            written = snd_pcm_recover(pcm_, static_cast<int>(written), 1);
            if (written < 0) {
                std::cerr << "snd_pcm_writei failed: " << snd_strerror(static_cast<int>(written)) << std::endl;
                running_ = false;
                break;
            }
        }
    }
}
