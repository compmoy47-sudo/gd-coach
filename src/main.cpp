#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>

using namespace geode::prelude;

namespace {
    struct CoachStats {
        int64_t attempts = 0;
        int64_t deaths = 0;
        int64_t completions = 0;
        int64_t bestDeathPercent = 0;
        int64_t practiceAttempts = 0;
        int64_t practiceDeaths = 0;
        int64_t cubeDeaths = 0;
        int64_t shipDeaths = 0;
        int64_t ballDeaths = 0;
        int64_t ufoDeaths = 0;
        int64_t waveDeaths = 0;
        int64_t robotDeaths = 0;
        int64_t spiderDeaths = 0;
        int64_t swingDeaths = 0;
        std::array<int64_t, 10> deathBuckets{};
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
        stats.cubeDeaths = mod->getSavedValue<int64_t>(prefix + "mode-cube-deaths", 0);
        stats.shipDeaths = mod->getSavedValue<int64_t>(prefix + "mode-ship-deaths", 0);
        stats.ballDeaths = mod->getSavedValue<int64_t>(prefix + "mode-ball-deaths", 0);
        stats.ufoDeaths = mod->getSavedValue<int64_t>(prefix + "mode-ufo-deaths", 0);
        stats.waveDeaths = mod->getSavedValue<int64_t>(prefix + "mode-wave-deaths", 0);
        stats.robotDeaths = mod->getSavedValue<int64_t>(prefix + "mode-robot-deaths", 0);
        stats.spiderDeaths = mod->getSavedValue<int64_t>(prefix + "mode-spider-deaths", 0);
        stats.swingDeaths = mod->getSavedValue<int64_t>(prefix + "mode-swing-deaths", 0);
        for (int i = 0; i < 10; ++i) {
            stats.deathBuckets[i] = mod->getSavedValue<int64_t>(
                prefix + "death-progress-" + std::to_string(i), 0
            );
        }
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
        mod->setSavedValue<int64_t>(prefix + "mode-cube-deaths", stats.cubeDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-ship-deaths", stats.shipDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-ball-deaths", stats.ballDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-ufo-deaths", stats.ufoDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-wave-deaths", stats.waveDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-robot-deaths", stats.robotDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-spider-deaths", stats.spiderDeaths);
        mod->setSavedValue<int64_t>(prefix + "mode-swing-deaths", stats.swingDeaths);
        for (int i = 0; i < 10; ++i) {
            mod->setSavedValue<int64_t>(
                prefix + "death-progress-" + std::to_string(i), stats.deathBuckets[i]
            );
        }
    }

    void recordModeDeath(CoachStats& stats, PlayerObject* player) {
        if (!player) return;
        if (player->m_isShip) ++stats.shipDeaths;
        else if (player->m_isBird) ++stats.ufoDeaths;
        else if (player->m_isBall) ++stats.ballDeaths;
        else if (player->m_isDart) ++stats.waveDeaths;
        else if (player->m_isRobot) ++stats.robotDeaths;
        else if (player->m_isSpider) ++stats.spiderDeaths;
        else if (player->m_isSwing) ++stats.swingDeaths;
        else ++stats.cubeDeaths;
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

        std::array<std::pair<char const*, int64_t>, 8> modes{{
            {"Cube", stats.cubeDeaths}, {"Ship", stats.shipDeaths},
            {"Ball", stats.ballDeaths}, {"UFO", stats.ufoDeaths},
            {"Wave", stats.waveDeaths}, {"Robot", stats.robotDeaths},
            {"Spider", stats.spiderDeaths}, {"Swing", stats.swingDeaths}
        }};
        auto weakest = std::max_element(
            modes.begin(), modes.end(),
            [](auto const& a, auto const& b) { return a.second < b.second; }
        );

        std::string deathMap;
        for (int i = 0; i < 10; ++i) {
            deathMap += fmt::format(
                "{}-{}%: {} deaths\\n", i * 10, i == 9 ? 100 : i * 10 + 9,
                stats.deathBuckets[i]
            );
        }

        std::string coaching;
        if (stats.deaths == 0) {
            coaching = "Play more normal-mode attempts to unlock useful coaching insights.";
        } else if (weakest->second == 0) {
            coaching = "No mode-specific weakness detected yet.";
        } else {
            coaching = fmt::format(
                "{} has the most recorded deaths ({}). Practice this mode in short, focused sessions.",
                weakest->first, weakest->second
            );
        }

        auto body = fmt::format(
            "Last tracked level: {}\\n\\n"
            "ATTEMPTS & RESULTS\\nAttempts: {}\\nDeaths: {}\\nCompletions: {}\\n"
            "Best progress before a recorded death: {}%\\n\\n"
            "PRACTICE\\nLevel entries: {}\\nDeaths: {}\\n\\n"
            "DEATHS BY MODE\\nCube: {}  Ship: {}  Ball: {}  UFO: {}\\n"
            "Wave: {}  Robot: {}  Spider: {}  Swing: {}\\n\\n"
            "DEATH MAP (progress ranges)\\n{}\\n"
            "COACHING INSIGHT\\n{}\\n\\n"
            "Data is stored locally on this device.",
            key, stats.attempts, stats.deaths, stats.completions, best,
            stats.practiceAttempts, stats.practiceDeaths,
            stats.cubeDeaths, stats.shipDeaths, stats.ballDeaths, stats.ufoDeaths,
            stats.waveDeaths, stats.robotDeaths, stats.spiderDeaths, stats.swingDeaths,
            deathMap, coaching
        );
        FLAlertLayer::create("GD Coach — Player Dashboard", body.c_str(), "Close")->show();
    }
}

class $modify(GDCoachPlayLayer, PlayLayer) {
    struct Fields {
        std::string levelKey;
        bool deathRecorded = false;
        bool tracking = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        m_fields->levelKey = makeLevelKey(level);
        m_fields->tracking = Mod::get()->getSettingValue<bool>("track-sessions") && !m_useReplay;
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
                auto bucket = std::clamp(static_cast<int>(percent / 10), 0, 9);
                ++stats.deathBuckets[bucket];
                recordModeDeath(stats, player);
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
