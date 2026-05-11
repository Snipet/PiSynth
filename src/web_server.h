#pragma once

#include <memory>
#include <string>

class AudioEngine;
namespace httplib { class Server; }

class WebServer {
public:
    WebServer(AudioEngine& engine, std::string host, int port);
    ~WebServer();

    WebServer(const WebServer&) = delete;
    WebServer& operator=(const WebServer&) = delete;

    void listen();
    void stop();

private:
    AudioEngine& engine_;
    std::string host_;
    int port_;
    std::unique_ptr<httplib::Server> server_;
};
