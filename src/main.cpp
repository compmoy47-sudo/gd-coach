#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cstdint>
#include <string>

using namespace geode::prelude;

namespace {
    struct CoachStats {
        int64_t attempts = 0;
        int64_t deaths = 0;
        int64_t completions = 0;
        int64_t bestDeathPercent = 0;
        int64_t practiceAttempts = 0;
        int64_t practiceDeaths = 0;
    };

    std::string makeLevelKey(GJGameLevel* level) {
        if (!level) return "unknown";
        auto id = level->m_levelID.value();
        if (id > 0) return "id-" + std::to_string(id);
        return "name-" + std::string(level->m_levelName);
    }

    CoachStats loadStats(std::string const& key) {
        auto mod = Mod::get();
        auto prefix = "level." + key + ".";
        CoachStats stats;
        stats.attempts = mod->getSavedValue<int64_t>(prefix + "attempts", 0);
        stats.deaths = mod->getSavedValue<int64_t>(prefix + "deaths", 0);
        stats.completions = mod->getSavedValue<int64_t>(prefix + "completions", 0);
        stats.bestDeathPercent = mod->getSavedValue<int64_t>(prefix + "best-death", 0);
        stats.practiceAttempts = mod->getSavedValue<int64_t>(prefix + "practice-attempts", 0);
        stats.practiceDeaths = mod->getSavedValue<int64_t>(prefix + "practice-deaths", 0);
        return stats;
    }

    void saveStats(std::string const& key, CoachStats const& stats) {
        auto mod = Mod::get();
        auto prefix = "level." + key + ".";
        mod->setSavedValue<int64_t>(prefix + "attempts", stats.attempts);
        mod->setSavedValue<int64_t>(prefix + "deaths", stats.deaths);
        mod->setSavedValue<int64_t>(prefix + "completions", stats.completions);
        mod->setSavedValue<int64_t>(prefix + "best-death", stats.bestDeathPercent);
        mod->setSavedValue<int64_t>(prefix + "practice-attempts", stats.practiceAttempts);
        mod->setSavedValue<int64_t>(prefix + "practice-deaths", stats.practiceDeaths);
    }

    void showCoachSummary() {
        auto mod = Mod::get();
        auto key = mod->getSavedValue<std::string>("last-level-key", "");
        if (key.empty()) {
            FLAlertLayer::create(
                "GD Coach",
                "No gameplay data yet. Enter a level with session tracking enabled, then play a few attempts.",
                "Close"
            )->show();
            return;
        }

        auto stats = loadStats(key);
        auto best = stats.bestDeathPercent;
        auto body = fmt::format(
            "Last tracked level: {}\n\n"
            "Attempts: {}\nDeaths: {}\nCompletions: {}\n"
            "Best progress before a recorded death: {}%\n\n"
            "Practice attempts: {}\nPractice deaths: {}\n\n"
            "Data is stored locally on this device.",
            key, stats.attempts, stats.deaths, stats.completions, best,
            stats.practiceAttempts, stats.practiceDeaths
        );
        FLAlertLayer::create("GD Coach — session stats", body.c_str(), "Close")->show();
    }
}

class $modify(GDCoachPlayLayer, PlayLayer) {
    struct Fields {
        std::string levelKey;
        bool deathRecorded = false;
        bool tracking = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        m_fields->levelKey = makeLevelKey(level);
        m_fields->tracking = Mod::get()->getSettingValue<bool>("track-sessions") && !useReplay;
        m_fields->deathRecorded = false;

        if (m_fields->tracking) {
            Mod::get()->setSavedValue<std::string>("last-level-key", m_fields->levelKey);
            auto stats = loadStats(m_fields->levelKey);
            // Normal attempts are counted in resetLevel(), which the game
            // calls when an attempt actually begins. Counting here as well
            // would double-count the first attempt.
            if (m_isPracticeMode && Mod::get()->getSettingValue<bool>("track-practice")) {
                ++stats.practiceAttempts;
            }
            saveStats(m_fields->levelKey, stats);
        }
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (m_fields->tracking && player && !m_fields->deathRecorded && object != m_anticheatSpike) {
            auto stats = loadStats(m_fields->levelKey);
            auto percent = static_cast<int64_t>(std::clamp(getCurrentPercent(), 0.f, 100.f));
            if (m_isPracticeMode) {
                if (Mod::get()->getSettingValue<bool>("track-practice")) {
                    ++stats.practiceDeaths;
                }
            } else {
                ++stats.deaths;
                stats.bestDeathPercent = std::max(stats.bestDeathPercent, percent);
            }
            saveStats(m_fields->levelKey, stats);
            m_fields->deathRecorded = true;
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->deathRecorded = false;

        if (!m_fields->tracking) return;
        auto stats = loadStats(m_fields->levelKey);
        // Practice resetLevel is also called for checkpoint respawns. Do not
        // count those as new practice sessions; practice attempts are counted
        // once when the PlayLayer is created.
        if (!m_isPracticeMode) {
            ++stats.attempts;
            saveStats(m_fields->levelKey, stats);
        }
    }

    void levelComplete() {
        if (m_fields->tracking && !m_isPracticeMode) {
            auto stats = loadStats(m_fields->levelKey);
            ++stats.completions;
            saveStats(m_fields->levelKey, stats);
        }
        PlayLayer::levelComplete();
    }
};

$on_mod(Loaded) {
    log::info("GD Coach loaded.");
}

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "open-menu",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return false;
            if (Mod::get()->getSettingValue<bool>("track-sessions")) {
                showCoachSummary();
            } else {
                FLAlertLayer::create(
                    "GD Coach",
                    "Session tracking is disabled. Enable it in the mod settings to collect gameplay statistics.",
                    "Close"
                )->show();
            }
            return true;
        }
    );
}
