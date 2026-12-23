#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static int getKey(const char* id) { return (int)Mod::get()->getSettingValue<int64_t>(id); }
static bool isEnabled() { return Mod::get()->getSettingValue<bool>("enable-custom"); }
static ccColor3B getTint(const char* id) {
    auto c = Mod::get()->getSettingValue<ccColor4B>(id);
    return {c.r, c.g, c.b};
}

static bool isNoclip = false;
static bool isSlowmo = false;
static bool isSpeedup = false;
static bool isHidden = false;
static bool isULDM = false;
static bool isHitbox = false;
static bool isFPS = false;
static bool isAutoCP = false;
static bool isAutoRestart = false;

static int totalDeaths = 0;
static int totalJumps = 0;
static int totalAttempts = 0;
static int framePerfect = 0;
static int totalClicks = 0;
static float levelTime = 0.f;
static int lastGroundFrames = 999;
static ccColor3B origColor = {255,255,255};

static CCLabelBMFont* statsLabel = nullptr;
static CCLabelBMFont* fpsLabel = nullptr;
static CCLabelBMFont* progressLabel = nullptr;

static void updateStatsLabel() {
    if (!statsLabel) return;
    float acc = 0.f;
    if (totalJumps > 0) {
        acc = (float)(totalJumps - totalDeaths) / (float)totalJumps * 100.f;
        if (acc < 0) acc = 0;
        if (acc > 100) acc = 100;
    }
    float fpPct = 0.f;
    if (totalJumps > 0) fpPct = (float)framePerfect / (float)totalJumps * 100.f;
    statsLabel->setString(fmt::format(
        "Deaths: {} | Attempts: {}\nJumps: {} | Clicks: {}\nAccuracy: {:.1f}% | Frame Perfect: {} ({:.1f}%)\nTime: {:.1f}s",
        totalDeaths, totalAttempts, totalJumps, totalClicks, acc, framePerfect, fpPct, levelTime
    ).c_str());
    statsLabel->setColor(getTint("tint-stats"));
}

class $modify(AllInOnePlayLayer, Play
