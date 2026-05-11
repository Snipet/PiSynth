#include "web_server.h"

#include "audio_engine.h"

#include <httplib.h>

#include <cstddef>
#include <iostream>
#include <string>

namespace {

constexpr const char* kIndexHtml = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>PiSynth</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
  body { font-family: system-ui, -apple-system, sans-serif; max-width: 520px;
         margin: 2em auto; padding: 0 1em; color: #222; background: #fafafa; }
  h1 { font-weight: 300; letter-spacing: 0.05em; }
  .freq { font-size: 3em; text-align: center; margin: 0.25em 0;
          font-variant-numeric: tabular-nums; }
  .freq small { font-size: 0.4em; color: #888; margin-left: 0.25em; }
  input[type=range] { width: 100%; }
  .row { display: flex; justify-content: space-between; font-size: 0.8em;
         color: #888; margin-top: 0.25em; }
  .presets { text-align: center; margin-top: 1.5em; }
  button { padding: 0.6em 1em; margin: 0.2em; border: 1px solid #ccc;
           background: white; border-radius: 6px; cursor: pointer;
           font-size: 0.95em; }
  button:hover { background: #f0f0f0; }
</style>
</head>
<body>
<h1>PiSynth</h1>
<div class="freq"><span id="value">440</span><small>Hz</small></div>
<input id="slider" type="range" min="40" max="2000" value="440" step="1">
<div class="row"><span>40 Hz</span><span>2000 Hz</span></div>
<div class="presets">
  <button data-freq="220">A3 (220)</button>
  <button data-freq="440">A4 (440)</button>
  <button data-freq="880">A5 (880)</button>
</div>
<script>
const slider = document.getElementById('slider');
const value = document.getElementById('value');

async function setFreq(hz) {
  const n = Number(hz);
  value.textContent = Math.round(n);
  slider.value = n;
  try {
    await fetch('/api/pitch', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({frequency: n})
    });
  } catch (e) {
    console.error('failed to set pitch', e);
  }
}

slider.addEventListener('input', () => setFreq(slider.value));
for (const b of document.querySelectorAll('button[data-freq]')) {
  b.addEventListener('click', () => setFreq(b.dataset.freq));
}

fetch('/api/pitch')
  .then(r => r.json())
  .then(d => {
    slider.value = d.frequency;
    value.textContent = Math.round(d.frequency);
  })
  .catch(() => {});
</script>
</body>
</html>
)HTML";

float parse_frequency_from_json(const std::string& body) {
    const auto key = body.find("frequency");
    if (key == std::string::npos) return -1.0f;
    const auto colon = body.find(':', key);
    if (colon == std::string::npos) return -1.0f;
    try {
        std::size_t consumed = 0;
        const float v = std::stof(body.substr(colon + 1), &consumed);
        return v;
    } catch (...) {
        return -1.0f;
    }
}

}

WebServer::WebServer(AudioEngine& engine, std::string host, int port)
    : engine_(engine),
      host_(std::move(host)),
      port_(port),
      server_(std::make_unique<httplib::Server>()) {

    server_->Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(kIndexHtml, "text/html; charset=utf-8");
    });

    server_->Get("/api/pitch", [this](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"frequency\":" + std::to_string(engine_.frequency()) + "}",
                        "application/json");
    });

    server_->Post("/api/pitch", [this](const httplib::Request& req, httplib::Response& res) {
        const float f = parse_frequency_from_json(req.body);
        if (!(f > 0.0f)) {
            res.status = 400;
            res.set_content("{\"error\":\"invalid or missing frequency\"}", "application/json");
            return;
        }
        engine_.set_frequency(f);
        res.set_content("{\"frequency\":" + std::to_string(engine_.frequency()) + "}",
                        "application/json");
    });
}

WebServer::~WebServer() {
    stop();
}

void WebServer::listen() {
    std::cerr << "PiSynth web UI listening on http://" << host_ << ":" << port_ << "/" << std::endl;
    if (!server_->listen(host_, port_)) {
        throw std::runtime_error("failed to bind " + host_ + ":" + std::to_string(port_));
    }
}

void WebServer::stop() {
    if (server_) server_->stop();
}
