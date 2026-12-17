#include "systems/save.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace saw {

namespace {

fs::path EnsureSaveDir() {
    fs::path dir;
#ifdef _WIN32
    if (const char* appData = std::getenv("APPDATA")) {
        dir = fs::path(appData) / "SAW-SunilaAgentWoman";
    }
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME")) {
        dir = fs::path(home) / "Library" / "Application Support" / "SAW-SunilaAgentWoman";
    }
#else
    if (const char* home = std::getenv("HOME")) {
        dir = fs::path(home) / ".local" / "share" / "SAW-SunilaAgentWoman";
    }
#endif
    if (dir.empty()) dir = fs::path(".saw_saves");

    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

bool ParseKeyVal(const std::string& line, std::string& k, std::string& v) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos) return false;
    k = line.substr(0, eq);
    v = line.substr(eq + 1);
    while (!v.empty() && (v.back() == '\r' || v.back() == '\n')) v.pop_back();
    return true;
}

} // namespace

std::string GetSaveDirectory() {
    return EnsureSaveDir().string();
}

void LoadSettings(GameSettings& out) {
    std::ifstream f(EnsureSaveDir() / "settings.cfg");
    if (!f.is_open()) return;
    std::string line, k, v;
    while (std::getline(f, line)) {
        if (!ParseKeyVal(line, k, v)) continue;
        try {
            if (k == "palette") out.palette = (std::stoi(v) == 1) ? PaletteMode::ClassicEGA : PaletteMode::Enhanced;
            else if (k == "crt") out.crtEnabled = (std::stoi(v) != 0);
            else if (k == "integer_scaling") out.integerScaling = (std::stoi(v) != 0);
            else if (k == "screen_shake") out.screenShake = (std::stoi(v) != 0);
            else if (k == "classic_lives") out.classicLives = (std::stoi(v) != 0);
            else if (k == "pc_speaker") out.pcSpeakerAudio = (std::stoi(v) != 0);
            else if (k == "sfx_vol") out.sfxVolume = std::clamp(std::stoi(v), 0, 100);
            else if (k == "music_vol") out.musicVolume = std::clamp(std::stoi(v), 0, 100);
        } catch (...) {}
    }
}

void SaveSettings(const GameSettings& s) {
    std::ofstream f(EnsureSaveDir() / "settings.cfg");
    if (!f.is_open()) return;
    f << "palette=" << (s.palette == PaletteMode::ClassicEGA ? 1 : 0) << "\n";
    f << "crt=" << (s.crtEnabled ? 1 : 0) << "\n";
    f << "integer_scaling=" << (s.integerScaling ? 1 : 0) << "\n";
    f << "screen_shake=" << (s.screenShake ? 1 : 0) << "\n";
    f << "classic_lives=" << (s.classicLives ? 1 : 0) << "\n";
    f << "pc_speaker=" << (s.pcSpeakerAudio ? 1 : 0) << "\n";
    f << "sfx_vol=" << s.sfxVolume << "\n";
    f << "music_vol=" << s.musicVolume << "\n";
}

bool LoadSaveSlot(int idx, SaveSlot& out) {
    out = SaveSlot{};
    out.slotIndex = idx;
    if (idx < 0 || idx >= NUM_SAVE_SLOTS) return false;
    std::ifstream f(EnsureSaveDir() / ("slot_" + std::to_string(idx + 1) + ".sav"));
    if (!f.is_open()) return false;

    std::string line, k, v;
    while (std::getline(f, line)) {
        if (!ParseKeyVal(line, k, v)) continue;
        try {
            if (k == "used") out.used = (std::stoi(v) != 0);
            else if (k == "episode") out.currentEpisode = std::clamp(std::stoi(v), 1, NUM_EPISODES);
            else if (k == "difficulty") out.difficulty = static_cast<Difficulty>(std::clamp(std::stoi(v), 0, 2));
            else if (k == "classic_lives") out.classicLives = (std::stoi(v) != 0);
            else if (k == "total_score") out.totalScore = std::max(0, std::stoi(v));
            else if (k == "ammo") out.ammo = std::clamp(std::stoi(v), 0, 999);
            else if (k == "lives") out.lives = std::clamp(std::stoi(v), 0, 99);
            else if (k.rfind("brief_", 0) == 0 && k.size() == 7) {
                int e = k[6] - '1';
                if (e >= 0 && e < NUM_EPISODES) out.seenBriefing[e] = (std::stoi(v) != 0);
            } else if (k.rfind("rec_", 0) == 0) {
                int e = 0, l = 0;
                if (std::sscanf(k.c_str(), "rec_%d_%d", &e, &l) == 2 &&
                    e >= 1 && e <= NUM_EPISODES && l >= 1 && l <= LEVELS_PER_EPISODE) {
                    LevelRecord r{};
                    int cl = 0, saw = 0, loot = 0;
                    if (std::sscanf(v.c_str(), "%d,%d,%d,%d,%d", &cl, &r.bestScore, &r.bestTimeSec, &saw, &loot) == 5) {
                        r.cleared = (cl != 0);
                        r.sawBonus = (saw != 0);
                        r.allLoot = (loot != 0);
                        out.records[e - 1][l - 1] = r;
                    }
                }
            }
        } catch (...) {}
    }
    if (out.used) out.RecomputeTotalScore();
    return out.used;
}

bool WriteSaveSlot(const SaveSlot& slot) {
    if (slot.slotIndex < 0 || slot.slotIndex >= NUM_SAVE_SLOTS) return false;
    std::ofstream f(EnsureSaveDir() / ("slot_" + std::to_string(slot.slotIndex + 1) + ".sav"));
    if (!f.is_open()) return false;

    f << "used=" << (slot.used ? 1 : 0) << "\n";
    f << "episode=" << slot.currentEpisode << "\n";
    f << "difficulty=" << static_cast<int>(slot.difficulty) << "\n";
    f << "classic_lives=" << (slot.classicLives ? 1 : 0) << "\n";
    f << "total_score=" << slot.totalScore << "\n";
    f << "ammo=" << slot.ammo << "\n";
    f << "lives=" << slot.lives << "\n";
    for (int e = 0; e < NUM_EPISODES; ++e) {
        f << "brief_" << (e + 1) << "=" << (slot.seenBriefing[e] ? 1 : 0) << "\n";
    }
    for (int e = 0; e < NUM_EPISODES; ++e) {
        for (int l = 0; l < LEVELS_PER_EPISODE; ++l) {
            const auto& r = slot.records[e][l];
            if (!r.cleared && r.bestScore == 0) continue;
            f << "rec_" << (e + 1) << "_" << (l + 1) << "="
              << (r.cleared ? 1 : 0) << ","
              << r.bestScore << ","
              << r.bestTimeSec << ","
              << (r.sawBonus ? 1 : 0) << ","
              << (r.allLoot ? 1 : 0) << "\n";
        }
    }
    return true;
}

void DeleteSaveSlot(int idx) {
    if (idx < 0 || idx >= NUM_SAVE_SLOTS) return;
    std::error_code ec;
    fs::remove(EnsureSaveDir() / ("slot_" + std::to_string(idx + 1) + ".sav"), ec);
}

std::vector<HighScoreEntry> LoadHighScores() {
    std::vector<HighScoreEntry> list;
    std::ifstream f(EnsureSaveDir() / "highscores.cfg");
    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) continue;
        std::stringstream ss(line);
        HighScoreEntry e;
        std::string sScore, sClr;
        if (std::getline(ss, e.label, ',') && std::getline(ss, sScore, ',') && std::getline(ss, sClr, ',')) {
            try {
                e.score = std::stoi(sScore);
                e.cleared = std::stoi(sClr);
                list.push_back(e);
            } catch (...) {}
        }
    }
    std::sort(list.begin(), list.end(), [](const HighScoreEntry& a, const HighScoreEntry& b) {
        return a.score > b.score;
    });
    if (list.size() > MAX_HIGH_SCORES) list.resize(MAX_HIGH_SCORES);
    return list;
}

void RecordHighScore(const std::string& label, int score, int cleared) {
    if (score <= 0) return;
    auto list = LoadHighScores();
    list.push_back(HighScoreEntry{label, score, cleared});
    std::sort(list.begin(), list.end(), [](const HighScoreEntry& a, const HighScoreEntry& b) {
        return a.score > b.score;
    });
    if (list.size() > MAX_HIGH_SCORES) list.resize(MAX_HIGH_SCORES);

    std::ofstream f(EnsureSaveDir() / "highscores.cfg");
    if (!f.is_open()) return;
    for (const auto& e : list) {
        f << e.label << "," << e.score << "," << e.cleared << "\n";
    }
}

} // namespace saw
