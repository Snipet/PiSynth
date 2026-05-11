#include "audio_engine.h"
#include "web_server.h"

#include <CLI/CLI.hpp>

#include <csignal>
#include <exception>
#include <iostream>
#include <string>

namespace {
WebServer* g_server = nullptr;

void handle_signal(int) {
    if (g_server) g_server->stop();
}
}

int main(int argc, char** argv) {
    CLI::App app{"PiSynth — sine wave synth with web UI for Raspberry Pi"};

    std::string device = "default";
    unsigned int sample_rate = 44100;
    float frequency = 440.0f;
    std::string host = "0.0.0.0";
    int port = 8080;

    app.add_option("-d,--device", device, "ALSA PCM device")->capture_default_str();
    app.add_option("-r,--sample-rate", sample_rate, "Sample rate (Hz)")->capture_default_str();
    app.add_option("-f,--frequency", frequency, "Initial sine frequency (Hz)")
        ->capture_default_str()
        ->check(CLI::Range(1.0f, 20000.0f));
    app.add_option("-H,--host", host, "HTTP bind host")->capture_default_str();
    app.add_option("-p,--port", port, "HTTP port")
        ->capture_default_str()
        ->check(CLI::Range(1, 65535));

    CLI11_PARSE(app, argc, argv);

    try {
        AudioEngine engine(device, sample_rate, frequency);
        engine.start();

        WebServer server(engine, host, port);
        g_server = &server;

        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);

        server.listen();

        g_server = nullptr;
        engine.stop();
    } catch (const std::exception& e) {
        std::cerr << "fatal: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
