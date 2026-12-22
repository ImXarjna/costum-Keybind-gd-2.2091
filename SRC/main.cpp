#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static int getKey(const char* id) { return (int)Mod::get()->getSettingValue<int64_t>(id); }
static bool isEnabled() { return Mod::get()->getSettingValue<bool>("enable-custom"); }
static ccColor3B getTint(const char* id) {
    auto c = Mod::get()->getSettingValue<ccColor4B>(id);
    return {c.r, c.g, c.b};
}

// ===== STATE =====
static bool isNoclip = false;
static bool isSlowmo = false;
static bool isSpeedup = false;
static bool isHidden = false;
static bool isULDM = false;
static bool isHitbox = false;
static bool isFPS = false;
static bool isAutoCP = false;
static bool isAutoRestart = false;

// ===== STATS - NOCLIP ACCURACY STYLE =====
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
    auto tint = getTint("tint-stats");
    statsLabel->setColor(tint);
}

class $modify(AllInOnePlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto ws = CCDirector::get()->getWinSize();
        totalAttempts++;
        statsLabel = CCLabelBMFont::create("", "chatFont.fnt");
        statsLabel->setScale(0.55f);
        statsLabel->setAnchorPoint({0.f, 1.f});
        statsLabel->setPosition({10.f, ws.height - 10.f});
        statsLabel->setZOrder(1000);
        statsLabel->setVisible(Mod::get()->getSettingValue<bool>("show-stats"));
        this->addChild(statsLabel);
        fpsLabel = CCLabelBMFont::create("FPS: 0", "bigFont.fnt");
        fpsLabel->setScale(0.4f);
        fpsLabel->setPosition({ ws.width - 50.f, ws.height - 20.f });
        fpsLabel->setZOrder(1000);
        fpsLabel->setVisible(false);
        this->addChild(fpsLabel);
        progressLabel = CCLabelBMFont::create("0%", "bigFont.fnt");
        progressLabel->setScale(0.7f);
        progressLabel->setColor(getTint("tint-progress"));
        progressLabel->setPosition({ ws.width / 2.f, ws.height - 20.f });
        progressLabel->setZOrder(1000);
        progressLabel->setVisible(Mod::get()->getSettingValue<bool>("show-stats"));
        this->addChild(progressLabel);
        if (this->m_player1) origColor = this->m_player1->getColor();
        updateStatsLabel();
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (!isEnabled()) return;
        levelTime += dt;
        if (isFPS && fpsLabel) {
            static float t = 0; t += dt;
            if (t >= 0.5f) {
                t = 0;
                int fps = (int)(1.0f / CCDirector::get()->getDeltaTime());
                if (fps > 240) fps = 240; if (fps < 0) fps = 0;
                fpsLabel->setString(fmt::format("FPS: {}", fps).c_str());
                if (fps >= 50) fpsLabel->setColor({0,255,0});
                else if (fps >= 30) fpsLabel->setColor({255,220,0});
                else fpsLabel->setColor({255,0,0});
            }
        }
        if (progressLabel && this->m_player1) {
            float pct = this->getCurrentPercent();
            progressLabel->setString(fmt::format("{:.1f}%", pct).c_str());
            progressLabel->setColor(getTint("tint-progress"));
        }
        {
            static float st = 0; st += dt;
            if (st >= 0.2f) { st = 0; updateStatsLabel(); }
        }
        if (this->m_player1) {
            bool onGround = this->m_player1->m_isOnGround;
            if (onGround) {
                lastGroundFrames++;
                if (lastGroundFrames > 10) lastGroundFrames = 10;
            } else {
                if (lastGroundFrames < 999) lastGroundFrames =
