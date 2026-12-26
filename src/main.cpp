#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <sstream>
#include <vector>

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

    struct ModeProfile {
        std::array<double, 8> share{};
        std::array<bool, 8> present{};
        double totalX = 0.0;
        bool valid = false;
    };

    ModeProfile inspectLevelModes(GJGameLevel* level) {
        ModeProfile profile;
        if (!level || level->m_levelString.empty()) return profile;

        auto encoded = std::string(level->m_levelString);
        auto decoded = std::string(LevelTools::base64DecodeString(encoded));
        auto const& data = decoded.empty() ? encoded : decoded;

        struct Portal { double x; int mode; };
        std::vector<Portal> portals;
        double maxX = 0.0;
        std::stringstream objects(data);
        std::string object;
        while (std::getline(objects, object, ';')) {
            if (object.empty()) continue;
            std::vector<std::string> fields;
            std::stringstream values(object);
            std::string value;
            while (std::getline(values, value, ',')) fields.push_back(value);
            if (fields.size() < 4) continue;

            int objectID = 0;
            double x = 0.0;
            try {
                if (fields[0] != "1" || fields[2] != "2") continue;
                objectID = std::stoi(fields[1]);
                x = std::stod(fields[3]);
            } catch (...) { continue; }
            maxX = std::max(maxX, x);

            int mode = -1;
            switch (objectID) {
                case 12: mode = 0; break;    // Cube
                case 13: mode = 1; break;    // Ship
                case 47: mode = 2; break;    // Ball
                case 111: mode = 3; break;   // UFO
                case 660: mode = 4; break;   // Wave
                case 745: mode = 5; break;   // Robot
                case 1331: mode = 6; break;  // Spider
                case 1933: mode = 7; break;  // Swing
                default: break;
            }
            if (mode >= 0) portals.push_back({x, mode});
        }

        if (maxX <= 0.0) return profile;
        std::sort(portals.begin(), portals.end(), [](auto const& a, auto const& b) {
            return a.x < b.x;
        });
        if (portals.empty() || portals.front().x > 0.0) portals.insert(portals.begin(), {0.0, 0});
        for (size_t i = 0; i < portals.size(); ++i) {
            auto start = std::clamp(portals[i].x, 0.0, maxX);
            auto end = i + 1 < portals.size()
                ? std::clamp(portals[i + 1].x, start, maxX) : maxX;
            profile.share[portals[i].mode] += end - start;
            profile.present[portals[i].mode] = true;
        }
        profile.totalX = maxX;
        for (auto& share : profile.share) share = (share / maxX) * 100.0;
        profile.valid = true;
        return profile;
    }

    void saveModeProfile(std::string const& key, ModeProfile const& profile) {
        if (!profile.valid) return;
        auto prefix = "level." + key + ".mode-profile.";
        Mod::get()->setSavedValue<bool>(prefix + "valid", true);
        for (int i = 0; i < 8; ++i) {
            Mod::get()->setSavedValue<float>(prefix + std::to_string(i), static_cast<float>(profile.share[i]));
        }
    }

    std::string formatModeProfile(std::string const& key) {
        auto prefix = "level." + key + ".mode-profile.";
        if (!Mod::get()->getSavedValue<bool>(prefix + "valid", false)) {
            return "No object-level scan saved for this level yet. Enter a downloaded level to inspect its portals.";
        }
        static constexpr std::array<char const*, 8> names{{
            "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"
        }};
        std::string report = "DETECTED GAMEPLAY SHARE (estimated by X distance)\\n\\n";
        int present = 0;
        auto target = Mod::get()->getSavedValue<int>("finder-target-mode", -1);
        for (int i = 0; i < 8; ++i) {
            auto share = Mod::get()->getSavedValue<float>(prefix + std::to_string(i), 0.f);
            if (share > 0.0f) ++present;
            report += fmt::format("{}: {:.1f}%{}\\n", names[i], share,
                i == target ? "  < TARGET" : "");
        }
        report += fmt::format("\\nDetected modes: {}/8", present);
        if (target >= 0 && target < 8) {
            auto targetShare = Mod::get()->getSavedValue<float>(prefix + std::to_string(target), 0.f);
            report += targetShare > 0.0f
                ? fmt::format("\\n\\nTARGET MODE FOUND: {} ({:.1f}%)", names[target], targetShare)
                : fmt::format("\\n\\nTARGET MODE NOT FOUND: {}", names[target]);
        }
        report += "\\n\\nThis is a portal-based estimate, not a frame-perfect measure. Dual, teleport and unusual trigger gameplay may affect accuracy.";
        return report;
    }

    std::string buildCoachPage(std::string const& key, int tab) {
        auto stats = loadStats(key);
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

        switch (tab) {
            case 0:
                return fmt::format(
                    "LEVEL OVERVIEW\n{}\n\n"
                    "Attempts: {}\nDeaths: {}\nCompletions: {}\n"
                    "Best progress at death: {}%\n\n"
                    "Practice entries: {}\nPractice deaths: {}\n\n"
                    "Your data is saved locally on this device.",
                    key, stats.attempts, stats.deaths, stats.completions,
                    stats.bestDeathPercent, stats.practiceAttempts, stats.practiceDeaths
                );
            case 1: {
                std::string result = "DEATHS BY GAME MODE\n\n";
                for (auto const& mode : modes) {
                    result += fmt::format("{}: {} deaths\n", mode.first, mode.second);
                }
                result += "\n";
                if (stats.deaths == 0) {
                    result += "Play some normal-mode attempts to collect enough data.";
                } else if (weakest->second == 0) {
                    result += "No mode-specific weakness detected yet.";
                } else {
                    result += fmt::format(
                        "Most deaths are recorded in {} ({}).\n"
                        "Try short practice sessions focused on this mode.",
                        weakest->first, weakest->second
                    );
                }
                return result;
            }
            case 2:
                if (stats.deaths == 0) {
                    return "TRAINING PLAN\n\n"
                        "1. Play 10 normal-mode attempts.\n"
                        "2. Let GD Coach collect death and mode statistics.\n"
                        "3. Open Player Analysis again to identify a focus mode.\n\n"
                        "A useful plan needs gameplay data first.";
                }
                return fmt::format(
                    "TRAINING PLAN\n\n"
                    "Main focus: {}\nRecorded deaths in this mode: {}\n\n"
                    "1. Open Practice Mode.\n"
                    "2. Work on short sections in the focus mode.\n"
                    "3. Return to Normal Mode and compare your next sessions.\n\n"
                    "This is a simple statistics-based suggestion, not an AI diagnosis.",
                    weakest->first, weakest->second
                );
            case 3: {
                std::string result = "DEATH MAP — PROGRESS RANGES\n\n";
                for (int i = 0; i < 10; ++i) {
                    auto bar = std::string(static_cast<size_t>(
                        std::min<int64_t>(stats.deathBuckets[i], 20)), '#');
                    result += fmt::format(
                        "{:>2}-{:>3}%  {:<20} {}\n",
                        i * 10, i == 9 ? 100 : i * 10 + 9,
                        bar, stats.deathBuckets[i]
                    );
                }
                result += "\nThis map groups deaths by level progress; it is not a spatial level heatmap.";
                return result;
            }
            case 4:
                return fmt::format(
                    "PROGRESS\n\n"
                    "Normal attempts: {}\n"
                    "Normal deaths: {}\n"
                    "Completions: {}\n"
                    "Best progress at death: {}%\n\n"
                    "Practice entries: {}\n"
                    "Practice deaths: {}\n\n"
                    "Completion rate: {}%",
                    stats.attempts, stats.deaths, stats.completions,
                    stats.bestDeathPercent, stats.practiceAttempts, stats.practiceDeaths,
                    stats.attempts > 0
                        ? (stats.completions * 100 / stats.attempts) : 0
                );
            case 5: {
                std::string result = "ACHIEVEMENTS\n\n";
                result += fmt::format("{}  First attempt recorded\n", stats.attempts >= 1 ? "[UNLOCKED]" : "[LOCKED]");
                result += fmt::format("{}  10 attempts\n", stats.attempts >= 10 ? "[UNLOCKED]" : "[LOCKED]");
                result += fmt::format("{}  100 attempts\n", stats.attempts >= 100 ? "[UNLOCKED]" : "[LOCKED]");
                result += fmt::format("{}  First completion\n", stats.completions >= 1 ? "[UNLOCKED]" : "[LOCKED]");
                result += fmt::format("{}  10 completions\n", stats.completions >= 10 ? "[UNLOCKED]" : "[LOCKED]");
                result += fmt::format("{}  50 practice entries\n", stats.practiceAttempts >= 50 ? "[UNLOCKED]" : "[LOCKED]");
                return result;
            }
            case 6:
                return fmt::format(
                    "SETTINGS & PRIVACY\\n\\n"
                    "Session tracking: {}\\n"
                    "Practice tracking: {}\\n"
                    "Open this mod's Geode settings to change these options.\\n\\n"
                    "Dashboard hotkey: F6 (customizable in Geode keybind settings).\\n"
                    "All gameplay statistics are stored locally. Replay playback is excluded.",
                    Mod::get()->getSettingValue<bool>("track-sessions") ? "ON" : "OFF",
                    Mod::get()->getSettingValue<bool>("track-practice") ? "ON" : "OFF"
                );
            case 7: {
                static constexpr std::array<char const*, 8> modeNames{{
                    "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"
                }};
                auto target = Mod::get()->getSavedValue<int>("finder-target-mode", -1);
                auto targetLine = target >= 0 && target < 8
                    ? fmt::format("Selected target: {}\\n", modeNames[target])
                    : "No target selected yet.\\n";
                auto difficulty = Mod::get()->getSavedValue<int>("finder-difficulty", 0);
                static constexpr std::array<char const*, 3> difficultyNames{{
                    "Any difficulty", "Non-Demon", "Demon only"
                }};
                auto difficultyLine = fmt::format("Difficulty: {}\\n\\n",
                    difficultyNames[std::clamp(difficulty, 0, 2)]);
                return "LEVEL FINDER\\n\\n" + targetLine + difficultyLine
                    + formatModeProfile(key)
                    + "\\n\\nChoose a mode and difficulty above. Until automated online candidate scanning is implemented, pick a Long / XL level manually in GD's browser and enter it. GD Coach then estimates the selected mode share from the downloaded level data.";
            }
            default:
                return "Unknown page.";
        }
    }

    class CoachPopup : public geode::Popup {
    protected:
        std::string m_levelKey;
        CCLabelBMFont* m_pageLabel = nullptr;
        CCLabelBMFont* m_sectionLabel = nullptr;
        std::array<CCMenuItemSpriteExtra*, 8> m_tabButtons{};
        CCNode* m_uiRoot = nullptr;
        CCLabelBMFont* m_scaleLabel = nullptr;
        Slider* m_scaleSlider = nullptr;
        CCMenuItemSpriteExtra* m_searchButton = nullptr;
        std::array<CCMenuItemSpriteExtra*, 8> m_modeSearchButtons{};
        std::array<CCMenuItemSpriteExtra*, 3> m_difficultyButtons{};
        float m_uiScale = 1.f;

        static constexpr std::array<char const*, 8> TAB_NAMES{{
            "OVERVIEW", "ANALYSIS", "TRAINING", "DEATH MAP",
            "PROGRESS", "ACHIEVEMENTS", "SETTINGS", "LEVEL FINDER"
        }};

        bool init(std::string const& key) {
            if (!geode::Popup::init(510.f, 320.f)) return false;
            m_levelKey = key;
            this->setTitle("GD COACH");

            // Scale the dashboard as one unit while keeping the popup close control native.
            m_uiScale = std::clamp(Mod::get()->getSavedValue<float>("ui-scale", 1.f), 0.8f, 1.2f);
            m_uiRoot = CCNode::create();
            if (!m_uiRoot) return false;
            m_uiRoot->setScale(m_uiScale);
            m_uiRoot->setPosition({255.f * (1.f - m_uiScale), 160.f * (1.f - m_uiScale)});
            m_mainLayer->addChild(m_uiRoot, 1);

            // Geometry Dash-inspired frame: dark inset panel, bright green controls and cyan accents.
            auto panel = CCLayerColor::create({24, 31, 39, 248}, 486.f, 278.f);
            panel->setPosition({12.f, 10.f});
            m_uiRoot->addChild(panel, -2);
            auto inner = CCLayerColor::create({54, 75, 58, 255}, 478.f, 270.f);
            inner->setPosition({16.f, 14.f});
            m_uiRoot->addChild(inner, -1);
            auto content = CCLayerColor::create({19, 39, 29, 245}, 322.f, 250.f);
            content->setPosition({166.f, 24.f});
            m_uiRoot->addChild(content, 0);
            auto sidebar = CCLayerColor::create({67, 128, 40, 255}, 136.f, 270.f);
            sidebar->setPosition({16.f, 14.f});
            m_uiRoot->addChild(sidebar, 1);
            auto header = CCLayerColor::create({112, 213, 54, 255}, 478.f, 34.f);
            header->setPosition({16.f, 250.f});
            m_uiRoot->addChild(header, 2);
            auto headerEdge = CCLayerColor::create({36, 210, 218, 255}, 478.f, 4.f);
            headerEdge->setPosition({16.f, 246.f});
            m_uiRoot->addChild(headerEdge, 3);

            auto title = CCLabelBMFont::create("GD COACH", "bigFont.fnt");
            title->setScale(0.72f);
            title->setPosition({255.f, 267.f});
            title->setColor({255, 255, 255});
            m_uiRoot->addChild(title, 4);

            auto navMenu = CCMenu::create();
            navMenu->setPosition({0.f, 0.f});
            m_uiRoot->addChild(navMenu, 5);

            for (int i = 0; i < static_cast<int>(TAB_NAMES.size()); ++i) {
                auto button = ButtonSprite::create(TAB_NAMES[i], "bigFont.fnt", "GJ_button_01.png", 0.42f);
                if (!button) continue;
                button->setScale(0.78f);
                auto item = CCMenuItemSpriteExtra::create(
                    button, this, menu_selector(CoachPopup::onTab)
                );
                item->setTag(i);
                m_tabButtons[i] = item;
                item->setPosition({84.f, 232.f - i * 25.f});
                navMenu->addChild(item);
            }

            // Dedicated Geometry Dash-style menu-size control in the sidebar footer.
            auto scaleTitle = CCLabelBMFont::create("MENU SCALE", "bigFont.fnt");
            scaleTitle->setScale(0.34f);
            scaleTitle->setColor({255, 220, 92});
            scaleTitle->setPosition({84.f, 32.f});
            m_uiRoot->addChild(scaleTitle, 6);

            m_scaleLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_scaleLabel->setScale(0.30f);
            m_scaleLabel->setColor({255, 255, 255});
            m_scaleLabel->setPosition({84.f, 17.f});
            m_scaleLabel->setString(fmt::format("{}%", static_cast<int>(m_uiScale * 100.f)).c_str());
            m_uiRoot->addChild(m_scaleLabel, 6);

            m_scaleSlider = Slider::create(
                this, menu_selector(CoachPopup::onScaleSlider), 0.72f
            );
            if (m_scaleSlider) {
                m_scaleSlider->setPosition({84.f, 52.f});
                m_scaleSlider->setValue((m_uiScale - 0.8f) / 0.4f);
                m_scaleSlider->setLiveDragging(true);
                m_uiRoot->addChild(m_scaleSlider, 7);
            }

            static constexpr std::array<char const*, 8> MODE_NAMES{{
                "CUBE", "SHIP", "BALL", "UFO", "WAVE", "ROBOT", "SPIDER", "SWING"
            }};
            for (int i = 0; i < static_cast<int>(MODE_NAMES.size()); ++i) {
                auto modeSprite = ButtonSprite::create(
                    MODE_NAMES[i], "bigFont.fnt", "GJ_button_01.png", 0.62f
                );
                auto modeItem = CCMenuItemSpriteExtra::create(
                    modeSprite, this, menu_selector(CoachPopup::onModeSearch)
                );
                modeItem->setTag(i);
                modeItem->setPosition({
                    i % 2 == 0 ? 260.f : 420.f,
                    190.f - (i / 2) * 43.f
                });
                m_modeSearchButtons[i] = modeItem;
                navMenu->addChild(modeItem);
            }

            static constexpr std::array<char const*, 3> DIFFICULTY_NAMES{{
                "ANY", "NON-DEMON", "DEMON"
            }};
            for (int i = 0; i < static_cast<int>(DIFFICULTY_NAMES.size()); ++i) {
                auto difficultySprite = ButtonSprite::create(
                    DIFFICULTY_NAMES[i], "bigFont.fnt", "GJ_button_01.png", 0.48f
                );
                auto difficultyItem = CCMenuItemSpriteExtra::create(
                    difficultySprite, this, menu_selector(CoachPopup::onDifficultySearch)
                );
                difficultyItem->setTag(i);
                difficultyItem->setPosition({260.f + i * 80.f, 34.f});
                m_difficultyButtons[i] = difficultyItem;
                navMenu->addChild(difficultyItem);
            }

            m_sectionLabel = CCLabelBMFont::create("OVERVIEW", "bigFont.fnt");
            if (!m_sectionLabel) return false;
            m_sectionLabel->setScale(0.62f);
            m_sectionLabel->setAnchorPoint({0.f, 0.5f});
            m_sectionLabel->setColor({255, 220, 92});
            m_sectionLabel->setPosition({170.f, 260.f});
            m_uiRoot->addChild(m_sectionLabel, 3);

            m_pageLabel = CCLabelBMFont::create(
                "", "bigFont.fnt", 315.f, kCCTextAlignmentLeft
            );
            if (!m_pageLabel) return false;
            m_pageLabel->setAnchorPoint({0.f, 1.f});
            m_pageLabel->setScale(0.42f);
            m_pageLabel->setPosition({170.f, 238.f});
            m_pageLabel->setColor({255, 255, 255});
            m_uiRoot->addChild(m_pageLabel, 3);

            showPage(0);
            return true;
        }

        void showPage(int tab) {
            tab = std::clamp(tab, 0, 7);
            if (m_sectionLabel) {
                m_sectionLabel->setString(TAB_NAMES[tab]);
            }
            for (auto button : m_modeSearchButtons) {
                if (button) button->setVisible(tab == 7);
            }
            for (auto button : m_difficultyButtons) {
                if (button) button->setVisible(tab == 7);
            }
            if (tab == 7) {
                auto selected = Mod::get()->getSavedValue<int>("finder-difficulty", 0);
                for (int i = 0; i < static_cast<int>(m_difficultyButtons.size()); ++i) {
                    if (!m_difficultyButtons[i]) continue;
                    auto texture = i == selected ? "GJ_button_02.png" : "GJ_button_01.png";
                    auto sprite = ButtonSprite::create(
                        i == 0 ? "ANY" : (i == 1 ? "NON-DEMON" : "DEMON"),
                        "bigFont.fnt", texture, 0.48f
                    );
                    if (sprite) m_difficultyButtons[i]->setSprite(sprite);
                }
            }
            for (int i = 0; i < static_cast<int>(m_tabButtons.size()); ++i) {
                if (m_tabButtons[i]) {
                    auto texture = i == tab ? "GJ_button_02.png" : "GJ_button_01.png";
                    auto sprite = ButtonSprite::create(TAB_NAMES[i], "bigFont.fnt", texture, 0.42f);
                    if (sprite) {
                        sprite->setScale(0.78f);
                        m_tabButtons[i]->setSprite(sprite);
                    }
                }
            }
            if (m_pageLabel) {
                auto content = buildCoachPage(m_levelKey, tab);
                m_pageLabel->setString(content.c_str());
            }
        }

        void applyScale(float value) {
            m_uiScale = std::clamp(value, 0.8f, 1.2f);
            Mod::get()->setSavedValue<float>("ui-scale", m_uiScale);
            if (m_uiRoot) {
                m_uiRoot->setScale(m_uiScale);
                m_uiRoot->setPosition({
                    255.f * (1.f - m_uiScale),
                    160.f * (1.f - m_uiScale)
                });
            }
            if (m_scaleLabel) {
                m_scaleLabel->setString(fmt::format("{}%", static_cast<int>(m_uiScale * 100.f)).c_str());
            }
        }

        void onScaleSlider(CCObject* sender) {
            auto slider = typeinfo_cast<Slider*>(sender);
            if (!slider) return;
            applyScale(0.8f + slider->getValue() * 0.4f);
        }

        void onDifficultySearch(CCObject* sender) {
            auto item = typeinfo_cast<CCNode*>(sender);
            if (!item) return;
            auto selected = std::clamp(item->getTag(), 0, 2);
            Mod::get()->setSavedValue<int>("finder-difficulty", selected);
            showPage(7);
        }

        void onModeSearch(CCObject* sender) {
            auto item = typeinfo_cast<CCNode*>(sender);
            if (!item) return;
            static constexpr std::array<char const*, 8> names{{
                "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"
            }};
            auto index = std::clamp(item->getTag(), 0, 7);
            Mod::get()->setSavedValue<int>("finder-target-mode", index);
            auto difficulty = Mod::get()->getSavedValue<int>("finder-difficulty", 0);
            static constexpr std::array<char const*, 3> difficultyNames{{
                "Any difficulty", "Non-Demon", "Demon only"
            }};
            auto message = fmt::format(
                "Target mode: {}\\nDifficulty filter: {}\\n\\n"
                "These are your requested filters. The current build does not yet automatically search and download candidate levels, because GD's online search does not expose a verified gameplay-mode filter. "
                "Choose a Long / XL level matching the selected difficulty in the browser and enter it. GD Coach will then estimate the mode share from its level data.",
                names[index], difficultyNames[std::clamp(difficulty, 0, 2)]
            );
            FLAlertLayer::create("GD Coach", message.c_str(), "Got it")->show();
        }

        void onTab(CCObject* sender) {
            auto item = typeinfo_cast<CCNode*>(sender);
            if (item) showPage(item->getTag());
        }

    public:
        static CoachPopup* create(std::string const& key) {
            auto ret = new CoachPopup();
            if (ret->init(key)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };

    void showCoachSummary() {
        auto key = Mod::get()->getSavedValue<std::string>("last-level-key", "");
        if (key.empty()) {
            FLAlertLayer::create(
                "GD Coach",
                "No gameplay data yet. Enter a level with session tracking enabled, then play a few attempts.",
                "Close"
            )->show();
            return;
        }
        auto popup = CoachPopup::create(key);
        if (popup) popup->show();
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
        auto modeProfile = inspectLevelModes(level);
        saveModeProfile(m_fields->levelKey, modeProfile);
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
