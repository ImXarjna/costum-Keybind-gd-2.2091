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

// ===== STATS =====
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
            if (this->m_player1->m_isOnGround) {
                lastGroundFrames = 0;
            } else {
                lastGroundFrames = 999;
            }
        }
        if (isAutoCP && this->m_isPracticeMode) {
            static float cpT = 0; cpT += dt;
            int interval = (int)Mod::get()->getSettingValue<int64_t>("auto-checkpoint-time");
            if (interval <= 0) interval = 3;
            if (cpT >= (float)interval) {
                cpT = 0;
                if (this->m_player1 && !this->m_player1->m_isDead) this->createCheckpoint();
            }
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (!isNoclip) {
            totalDeaths++;
            updateStatsLabel();
            if (isAutoRestart) {
                this->scheduleOnce(schedule_selector(AllInOnePlayLayer::doAutoRestart), 0.3f);
            }
        }
        PlayLayer::destroyPlayer(player, obj);
    }
    void doAutoRestart(float dt) {
        this->resetLevel();
    }

    void resetLevel() {
        levelTime = 0.f;
        lastGroundFrames = 999;
        PlayLayer::resetLevel();
    }

    void toggleULDM() {
        isULDM = !isULDM;
        auto gm = GameManager::get();
        if (isULDM) {
            gm->m_lowDetailMode = true;
            if (this->m_backgroundSprite) this->m_backgroundSprite->setVisible(false);
            if (this->m_groundLayer) this->m_groundLayer->setVisible(false);
            if (this->m_objects) {
                for (auto obj : CCArrayExt<GameObject*>(this->m_objects)) {
                    if (!obj) continue;
                    obj->m_hasNoGlow = true;
                }
            }
            Notification::create("ULDM ON - FPS Naik!", NotificationIcon::Success)->show();
        } else {
            gm->m_lowDetailMode = false;
            if (this->m_backgroundSprite) this->m_backgroundSprite->setVisible(true);
            if (this->m_groundLayer) this->m_groundLayer->setVisible(true);
            Notification::create("ULDM OFF!", NotificationIcon::Success)->show();
        }
    }

    void toggleNoclip() {
        isNoclip = !isNoclip;
        auto tint = getTint("tint-noclip");
        if (this->m_player1) {
            this->m_player1->m_isNoClip = isNoclip;
            if (isNoclip) {
                this->m_player1->setColor(tint);
                if (this->m_player1->m_baseColor) this->m_player1->m_baseColor->m_color = tint;
            } else {
                this->m_player1->setColor(origColor);
                if (this->m_player1->m_baseColor) this->m_player1->m_baseColor->m_color = origColor;
            }
        }
        if (this->m_player2) this->m_player2->m_isNoClip = isNoclip;
        Notification::create(isNoclip ? "NOCLIP ON! (Tint Custom)" : "NOCLIP OFF", NotificationIcon::Success)->show();
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (!isEnabled()) { PlayLayer::keyDown(key, timestamp); return; }
        int k = (int)key;
        totalClicks++;
        if (k == getKey("keybind-jump")) {
            totalJumps++;
            if (lastGroundFrames <= 2) {
                framePerfect++;
                Notification::create("FRAME PERFECT!", NotificationIcon::Success)->show();
            }
            lastGroundFrames = 999;
            if (this->m_player1) this->m_player1->pushButton(PlayerButton::Jump);
            updateStatsLabel();
            return;
        }
        if (k == getKey("keybind-jump-p2")) {
            totalJumps++;
            if (this->m_player2) this->m_player2->pushButton(PlayerButton::Jump);
            updateStatsLabel();
            return;
        }
        if (k == getKey("keybind-left")) { if (this->m_player1) this->m_player1->pushButton(PlayerButton::Left); return; }
        if (k == getKey("keybind-right")) { if (this->m_player1) this->m_player1->pushButton(PlayerButton::Right); return; }
        if (k == getKey("keybind-checkpoint")) {
            if (this->m_isPracticeMode) { this->createCheckpoint(); Notification::create("Checkpoint!", NotificationIcon::Success)->show(); }
            else Notification::create("Masuk Practice dulu!", NotificationIcon::Warning)->show();
            return;
        }
        if (k == getKey("keybind-del-checkpoint")) {
            if (this->m_isPracticeMode) { this->removeCheckpoint(); Notification::create("Checkpoint dihapus!", NotificationIcon::Success)->show(); }
            return;
        }
        if (k == getKey("keybind-practice")) {
            this->togglePracticeMode(!this->m_isPracticeMode);
            Notification::create(this->m_isPracticeMode ? "Practice ON" : "Practice OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-restart")) { this->resetLevel(); return; }
        if (k == getKey("keybind-pause")) { this->pauseGame(); return; }
        if (k == getKey("keybind-hide-ui")) {
            isHidden = !isHidden;
            if (this->m_uiLayer) this->m_uiLayer->setVisible(!isHidden);
            if (this->m_progressBar) this->m_progressBar->setVisible(!isHidden);
            if (statsLabel) statsLabel->setVisible(!isHidden && Mod::get()->getSettingValue<bool>("show-stats"));
            Notification::create(isHidden ? "UI Hidden!" : "UI Muncul!", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-noclip")) { this->toggleNoclip(); return; }
        if (k == getKey("keybind-slowmo")) {
            isSlowmo = !isSlowmo;
            if (isSlowmo) { isSpeedup = false; CCDirector::get()->getScheduler()->setTimeScale(0.5f); Notification::create("Slowmo 0.5x!", NotificationIcon::Success)->show(); }
            else { CCDirector::get()->getScheduler()->setTimeScale(1.0f); Notification::create("Normal!", NotificationIcon::Success)->show(); }
            return;
        }
        if (k == getKey("keybind-speedup")) {
            isSpeedup = !isSpeedup;
            if (isSpeedup) { isSlowmo = false; CCDirector::get()->getScheduler()->setTimeScale(2.0f); Notification::create("Speed 2x!", NotificationIcon::Success)->show(); }
            else { CCDirector::get()->getScheduler()->setTimeScale(1.0f); Notification::create("Normal!", NotificationIcon::Success)->show(); }
            return;
        }
        if (k == getKey("keybind-uldm")) { this->toggleULDM(); return; }
        if (k == getKey("keybind-hitbox")) {
            isHitbox = !isHitbox;
            GameManager::get()->m_showHitboxes = isHitbox;
            this->m_debugDraw = isHitbox;
            Notification::create(isHitbox ? "Hitbox ON!" : "Hitbox OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-fps")) {
            isFPS = !isFPS;
            if (fpsLabel) fpsLabel->setVisible(isFPS);
            Notification::create(isFPS ? "FPS ON!" : "FPS OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-auto-checkpoint")) {
            isAutoCP = !isAutoCP;
            if (isAutoCP && !this->m_isPracticeMode) this->togglePracticeMode(true);
            Notification::create(isAutoCP ? "Auto CP ON!" : "Auto CP OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-auto-restart")) {
            isAutoRestart = !isAutoRestart;
            Notification::create(isAutoRestart ? "Auto Restart ON!" : "Auto Restart OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-reset-stats")) {
            totalDeaths = 0; totalJumps = 0; framePerfect = 0; totalClicks = 0; totalAttempts = 0; levelTime = 0;
            updateStatsLabel();
            Notification::create("Stats di-reset!", NotificationIcon::Success)->show();
            return;
        }
        PlayLayer::keyDown(key, timestamp);
    }

    void keyUp(enumKeyCodes key, double timestamp) {
        if (!isEnabled()) { PlayLayer::keyUp(key, timestamp); return; }
        int k = (int)key;
        if (k == getKey("keybind-jump")) { if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Jump); return; }
        if (k == getKey("keybind-jump-p2")) { if (this->m_player2) this->m_player2->releaseButton(PlayerButton::Jump); return; }
        if (k == getKey("keybind-left")) { if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Left); return; }
        if (k == getKey("keybind-right")) { if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Right); return; }
        PlayLayer::keyUp(key, timestamp);
    }

    void onQuit() {
        isNoclip = false; isSlowmo = false; isSpeedup = false; isHidden = false;
        isULDM = false; isHitbox = false; isFPS = false; isAutoCP = false; isAutoRestart = false;
        totalDeaths = 0; totalJumps = 0; framePerfect = 0; totalClicks = 0; levelTime = 0;
        GameManager::get()->m_lowDetailMode = false;
        GameManager::get()->m_showHitboxes = false;
        CCDirector::get()->getScheduler()->setTimeScale(1.0f);
        PlayLayer::onQuit();
    }
};

$on_mod(Loaded) {
    log::info("Custom Keybind V2 v2.0.0 loaded! ALL IN ONE ready.");
}
