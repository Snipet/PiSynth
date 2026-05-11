#pragma once

#include <atomic>
#include <string>
#include <thread>

struct _snd_pcm;

class AudioEngine {
public:
    AudioEngine(std::string device, unsigned int sample_rate, float initial_frequency);
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    void start();
    void stop();

    void set_frequency(float hz);
    float frequency() const;

private:
    void run();

    std::string device_;
    unsigned int sample_rate_;
    std::atomic<float> frequency_;
    std::atomic<bool> running_;
    std::thread thread_;
    _snd_pcm* pcm_ = nullptr;
};
