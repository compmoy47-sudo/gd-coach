#include <Geode/Geode.hpp>
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>

using namespace geode::prelude;

namespace {
using Clock = std::chrono::steady_clock;
struct Metrics {
    std::array<float, 240> frames{};
    std::array<double, 120> inputs{};
    size_t framePos = 0, frameCount = 0, inputPos = 0, inputCount = 0;
    Clock::time_point lastInput{}, lastReport{};
    uint64_t inputEvents = 0, spikeCount = 0;
    bool hadInput = false;
    float worstFrame = 0.f;

    void frame(float dt) {
        if (!std::isfinite(dt) || dt <= 0.f || dt > 1.f) return;
        frames[framePos] = dt;
        framePos = (framePos + 1) % frames.size();
        frameCount = std::min(frameCount + 1, frames.size());
        worstFrame = std::max(worstFrame, dt);
        if (dt > .025f) ++spikeCount;
    }
    void input(Clock::time_point now) {
        if (hadInput) {
            double ms = std::chrono::duration<double, std::milli>(now - lastInput).count();
            if (ms >= 0.0 && ms < 60000.0) {
                inputs[inputPos] = ms;
                inputPos = (inputPos + 1) % inputs.size();
                inputCount = std::min(inputCount + 1, inputs.size());
            }
        }
        lastInput = now;
        hadInput = true;
        ++inputEvents;
    }
    float avgFrameMs() const {
        if (!frameCount) return 0.f;
        float sum = 0.f;
        for (size_t i = 0; i < frameCount; ++i) sum += frames[i];
        return sum * 1000.f / static_cast<float>(frameCount);
    }
    float p95FrameMs() const {
        if (!frameCount) return 0.f;
        auto copy = frames;
        std::sort(copy.begin(), copy.begin() + frameCount);
        auto idx = static_cast<size_t>(std::ceil(frameCount * .95)) - 1;
        return copy[idx] * 1000.f;
    }
    double avgInputInterval() const {
        if (!inputCount) return 0.0;
        double sum = 0.0;
        for (size_t i = 0; i < inputCount; ++i) sum += inputs[i];
        return sum / static_cast<double>(inputCount);
    }
};
Metrics g;
bool enabled(char const* key) { return Mod::get()->getSettingValue<bool>(key); }
void report() {
    auto now = Clock::now();
    if (g.lastReport.time_since_epoch().count() != 0 &&
        std::chrono::duration<float>(now - g.lastReport).count() < 5.f) return;
    g.lastReport = now;
    if (!enabled("log-report")) return;
    float avg = g.avgFrameMs();
    float fps = avg > 0.f ? 1000.f / avg : 0.f;
    log::info("[GD Low Latency] frame avg={:.2f}ms p95={:.2f}ms worst={:.2f}ms (~{:.1f} FPS), spikes(>25ms)={}, input callbacks={}, mean interval={:.2f}ms",
        avg, g.p95FrameMs(), g.worstFrame * 1000.f, fps, g.spikeCount,
        g.inputEvents, g.avgInputInterval());
    g.worstFrame = 0.f;
    g.spikeCount = 0;
}
}

class $modify(LowLatencyPlayLayer, PlayLayer) {
    void update(float dt) {
        if (enabled("frame-monitor")) {
            g.frame(dt);
            if (dt > .025f && enabled("warn-spikes"))
                log::warn("[GD Low Latency] Frame spike: {:.2f} ms", dt * 1000.f);
            report();
        }
        PlayLayer::update(dt);
    }
};

class $modify(LowLatencyBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool player1) {
        if (down && enabled("input-monitor")) g.input(Clock::now());
        GJBaseGameLayer::handleButton(down, button, player1);
    }
};

$on_mod(Loaded) {
    log::info("GD Low Latency v1.0.0 loaded. Diagnostics are observational; no physics or input timing is modified.");
}
