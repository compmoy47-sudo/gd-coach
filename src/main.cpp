#define NOMINMAX
#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>

#ifdef GEODE_IS_WINDOWS
#include <Windows.h>
#include <avrt.h>
#include <mmsystem.h>
#include <gl/GL.h>
#endif

using namespace geode::prelude;

namespace {
using Clock = std::chrono::steady_clock;

enum class Profile : std::uint8_t { Off, Balanced, VSyncOff, LowestLatency };

struct Settings {
    Profile profile = Profile::LowestLatency;
    bool reduceParticles = false;
    bool inputMonitor = false;
    bool frameMonitor = false;
    bool logReport = false;
    bool warnSpikes = false;
    bool timerResolution = false;
};

template <typename T, std::size_t N>
struct SampleRing {
    std::array<T, N> values{};
    std::size_t next = 0;
    std::size_t count = 0;

    void push(T value) {
        values[next] = value;
        next = (next + 1) % N;
        count = std::min(count + 1, N);
    }

    double average() const {
        if (!count) return 0.0;
        double sum = 0.0;
        for (std::size_t i = 0; i < count; ++i) sum += static_cast<double>(values[i]);
        return sum / static_cast<double>(count);
    }

    double percentile95() const {
        if (!count) return 0.0;
        std::array<T, N> sorted{};
        for (std::size_t i = 0; i < count; ++i) sorted[i] = values[i];
        std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(count));
        std::size_t index = static_cast<std::size_t>(std::ceil(static_cast<double>(count) * 0.95)) - 1;
        return static_cast<double>(sorted[index]);
    }

    T maximum() const {
        T result{};
        for (std::size_t i = 0; i < count; ++i) result = std::max(result, values[i]);
        return result;
    }
};

struct Runtime {
    Settings settings{};
    Clock::time_point lastSettingsRead{};
    Clock::time_point lastFrame{};
    Clock::time_point lastInput{};
    Clock::time_point lastWarning{};
    Clock::time_point lastReport{};
    bool inputPending = false;
    SampleRing<double, 240> frameMs;
    SampleRing<double, 120> inputToDrawMs;
    SampleRing<double, 120> gpuDrainMs;
    std::uint64_t frameSpikes = 0;
    std::uint64_t inputSamples = 0;
    std::uint64_t gpuDrains = 0;
    double worstFrameMs = 0.0;
};

Runtime g;

Profile parseProfile(std::string const& value) {
    if (value == "Off") return Profile::Off;
    if (value == "Balanced") return Profile::Balanced;
    if (value == "VSync Off") return Profile::VSyncOff;
    return Profile::LowestLatency;
}

void refreshSettings() {
    auto now = Clock::now();
    if (g.lastSettingsRead.time_since_epoch().count() != 0 &&
        std::chrono::duration<double>(now - g.lastSettingsRead).count() < 0.5) return;
    g.lastSettingsRead = now;

    auto mod = Mod::get();
    g.settings.profile = parseProfile(mod->getSettingValue<std::string>("latency-profile"));
    g.settings.reduceParticles = mod->getSettingValue<bool>("reduce-particles");
    g.settings.inputMonitor = mod->getSettingValue<bool>("input-monitor");
    g.settings.frameMonitor = mod->getSettingValue<bool>("frame-monitor");
    g.settings.logReport = mod->getSettingValue<bool>("log-report");
    g.settings.warnSpikes = mod->getSettingValue<bool>("warn-spikes");
    g.settings.timerResolution = mod->getSettingValue<bool>("timer-resolution");
}

bool lowestLatencyProfile() {
    return g.settings.profile == Profile::LowestLatency;
}

bool vsyncOffProfile() {
    return g.settings.profile == Profile::VSyncOff ||
           g.settings.profile == Profile::LowestLatency;
}

bool systemTuningEnabled() {
    return g.settings.profile == Profile::Balanced ||
           g.settings.profile == Profile::VSyncOff ||
           g.settings.profile == Profile::LowestLatency;
}

void noteInput() {
    if (!g.settings.inputMonitor) return;
    g.lastInput = Clock::now();
    g.inputPending = true;
}

void recordFrameStart(Clock::time_point now) {
    if (g.settings.frameMonitor && g.lastFrame.time_since_epoch().count() != 0) {
        double ms = std::chrono::duration<double, std::milli>(now - g.lastFrame).count();
        if (std::isfinite(ms) && ms > 0.0 && ms < 1000.0) {
            g.frameMs.push(ms);
            g.worstFrameMs = std::max(g.worstFrameMs, ms);
            if (ms > 25.0) {
                ++g.frameSpikes;
                if (g.settings.warnSpikes &&
                    (g.lastWarning.time_since_epoch().count() == 0 ||
                     std::chrono::duration<double>(now - g.lastWarning).count() >= 1.0)) {
                    g.lastWarning = now;
                    log::warn("[GD Low Latency] Frame spike: {:.2f} ms", ms);
                }
            }
        }
    }

    if (g.settings.inputMonitor && g.inputPending) {
        double ms = std::chrono::duration<double, std::milli>(now - g.lastInput).count();
        if (std::isfinite(ms) && ms >= 0.0 && ms < 1000.0) {
            g.inputToDrawMs.push(ms);
            ++g.inputSamples;
        }
        g.inputPending = false;
    }
    g.lastFrame = now;
}

void reportIfDue() {
    if (!g.settings.logReport) return;
    auto now = Clock::now();
    if (g.lastReport.time_since_epoch().count() != 0 &&
        std::chrono::duration<double>(now - g.lastReport).count() < 5.0) return;
    g.lastReport = now;

    log::info(
        "[GD Low Latency] frame avg={:.2f}ms p95={:.2f}ms worst={:.2f}ms; "
        "input→draw avg={:.2f}ms p95={:.2f}ms (n={}); GPU queue drain avg={:.2f}ms p95={:.2f}ms (n={}); spikes={}",
        g.frameMs.average(), g.frameMs.percentile95(), g.worstFrameMs,
        g.inputToDrawMs.average(), g.inputToDrawMs.percentile95(), g.inputSamples,
        g.gpuDrainMs.average(), g.gpuDrainMs.percentile95(), g.gpuDrains,
        g.frameSpikes
    );
    g.worstFrameMs = 0.0;
    g.frameSpikes = 0;
    g.inputSamples = 0;
    g.gpuDrains = 0;
}

#ifdef GEODE_IS_WINDOWS
namespace win {
    using SwapIntervalFn = BOOL (WINAPI*)(int);
    using GetSwapIntervalFn = int (WINAPI*)();

    SwapIntervalFn setSwapInterval = nullptr;
    GetSwapIntervalFn getSwapInterval = nullptr;
    bool swapFunctionsResolved = false;
    bool swapControlUnavailableLogged = false;
    bool vsyncOverrideActive = false;
    int originalSwapInterval = 1;

    bool timerResolutionActive = false;
    HANDLE mmcssHandle = nullptr;
    DWORD mmcssThreadId = 0;
    bool mmcssFailureLogged = false;

    bool hasCurrentGLContext() {
        return wglGetCurrentContext() != nullptr;
    }

    void resolveSwapFunctions() {
        if (swapFunctionsResolved || !hasCurrentGLContext()) return;
        swapFunctionsResolved = true;
        auto setProc = wglGetProcAddress("wglSwapIntervalEXT");
        auto getProc = wglGetProcAddress("wglGetSwapIntervalEXT");
        auto validProc = [](PROC proc) {
            return proc != nullptr &&
                   proc != reinterpret_cast<PROC>(1) &&
                   proc != reinterpret_cast<PROC>(2) &&
                   proc != reinterpret_cast<PROC>(3) &&
                   proc != reinterpret_cast<PROC>(-1);
        };
        if (validProc(setProc)) setSwapInterval = reinterpret_cast<SwapIntervalFn>(setProc);
        if (validProc(getProc)) getSwapInterval = reinterpret_cast<GetSwapIntervalFn>(getProc);
        if ((!setSwapInterval || !getSwapInterval) && !swapControlUnavailableLogged) {
            swapControlUnavailableLogged = true;
            log::warn("[GD Low Latency] WGL_EXT_swap_control is unavailable; VSync cannot be changed by this mod.");
        }
    }

    void applyVsyncOverride(bool disableVsync) {
        if (disableVsync == vsyncOverrideActive) return;
        if (!hasCurrentGLContext()) return;
        resolveSwapFunctions();
        if (!setSwapInterval || !getSwapInterval) return;

        if (disableVsync && !vsyncOverrideActive) {
            originalSwapInterval = getSwapInterval();
            if (setSwapInterval(0)) {
                int const appliedInterval = getSwapInterval();
                if (appliedInterval == 0) {
                    vsyncOverrideActive = true;
                    log::info("[GD Low Latency] VSync disabled for the current OpenGL context (previous interval {}).", originalSwapInterval);
                }
                else {
                    // A driver profile can override the requested interval. Restore the
                    // previous value and do not call glFinish unless VSync is confirmed off.
                    setSwapInterval(originalSwapInterval);
                    log::warn("[GD Low Latency] Driver reports swap interval {} after the VSync-off request; GPU queue drain is disabled.", appliedInterval);
                }
            }
            else {
                log::warn("[GD Low Latency] Windows driver rejected the VSync override.");
            }
        }
        else if (!disableVsync && vsyncOverrideActive) {
            if (setSwapInterval(originalSwapInterval)) {
                vsyncOverrideActive = false;
                log::info("[GD Low Latency] Restored the previous VSync interval ({}).", originalSwapInterval);
            }
        }
    }

    void applyTimerResolution(bool enabled) {
        if (enabled && !timerResolutionActive) {
            if (timeBeginPeriod(1) == TIMERR_NOERROR) {
                timerResolutionActive = true;
                log::info("[GD Low Latency] Requested 1 ms timer resolution.");
            }
            else log::warn("[GD Low Latency] Windows rejected the 1 ms timer resolution request.");
        }
        else if (!enabled && timerResolutionActive) {
            if (timeEndPeriod(1) == TIMERR_NOERROR) timerResolutionActive = false;
        }
    }

    void applyGameScheduling(bool enabled) {
        DWORD currentThread = GetCurrentThreadId();
        if (enabled && !mmcssHandle) {
            DWORD taskIndex = 0;
            HANDLE handle = AvSetMmThreadCharacteristicsW(L"Games", &taskIndex);
            if (handle) {
                if (AvSetMmThreadPriority(handle, AVRT_PRIORITY_NORMAL)) {
                    mmcssHandle = handle;
                    mmcssThreadId = currentThread;
                    log::info("[GD Low Latency] Registered the game thread with Windows MMCSS (Games task).");
                }
                else {
                    AvRevertMmThreadCharacteristics(handle);
                    if (!mmcssFailureLogged) {
                        mmcssFailureLogged = true;
                        log::warn("[GD Low Latency] MMCSS Games task was found, but thread priority registration failed.");
                    }
                }
            }
            else if (!mmcssFailureLogged) {
                mmcssFailureLogged = true;
                log::warn("[GD Low Latency] Windows MMCSS Games task is unavailable; continuing without thread scheduling changes.");
            }
        }
        else if (!enabled && mmcssHandle && mmcssThreadId == currentThread) {
            AvRevertMmThreadCharacteristics(mmcssHandle);
            mmcssHandle = nullptr;
            mmcssThreadId = 0;
            log::info("[GD Low Latency] Restored normal Windows scheduling for the game thread.");
        }
    }

    void applySystemTuning() {
        bool enabled = systemTuningEnabled();
        applyTimerResolution(enabled && g.settings.timerResolution);
        applyGameScheduling(enabled);
    }

    void drainGpuQueue() {
        // Do not add a blocking wait unless VSync was actually disabled.
        // Otherwise glFinish can only add cost while the swap still waits for refresh.
        if (!lowestLatencyProfile() || !vsyncOverrideActive || !hasCurrentGLContext()) return;
        auto start = Clock::now();
        glFinish();
        double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        if (std::isfinite(ms) && ms >= 0.0 && ms < 1000.0) {
            g.gpuDrainMs.push(ms);
            ++g.gpuDrains;
        }
    }
}
#endif
}

class $modify(LowLatencyDirector, CCDirector) {
    void drawScene() {
        refreshSettings();
#ifdef GEODE_IS_WINDOWS
        win::applySystemTuning();
        win::applyVsyncOverride(vsyncOffProfile());
#endif
        if (g.settings.frameMonitor || (g.settings.inputMonitor && g.inputPending)) {
            recordFrameStart(Clock::now());
        }

        CCDirector::drawScene();

#ifdef GEODE_IS_WINDOWS
        win::drainGpuQueue();
#endif
        reportIfDue();
    }
};

class $modify(LowLatencyBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool player1) {
        if (down) noteInput();
        GJBaseGameLayer::handleButton(down, button, player1);
    }
};

class $modify(LowLatencyParticles, CCParticleSystemQuad) {
    void draw() {
        if (g.settings.reduceParticles) return;
        CCParticleSystemQuad::draw();
    }
};

$on_mod(Loaded) {
    refreshSettings();
    log::info(
        "GD Low Latency v1.2.1 loaded. Profile: {}. No game physics or input timing is modified.",
        static_cast<int>(g.settings.profile)
    );
}

