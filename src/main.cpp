#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
using namespace geode::prelude;
static int getKey(const char* id) { return (int)Mod::get()->getSettingValue<int64_t>(id); }
static bool isEnabled() { return Mod::get()->getSettingValue<bool>("enable-custom"); }
static bool isNoclip = false;
static bool isSlowmo = false;
static bool isSpeedup = false;
static bool isHidden = false;
static bool isULDM = false;
static bool isHitbox = false;
static bool isFPS = true;
static bool isAutoCP = false;
static bool isAutoRestart = false;
static int totalJumps = 0;
static int framePerfect = 0;
static int totalClicks = 0;
static int lastGroundFrames = 999;
static float totalTime = 0.f;
static std::vector<float> clickTimes;
static CCLabelBMFont* fpsLabel = nullptr;
static CCLabelBMFont* cpsLabel = nullptr;
class $modify(AllInOnePlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        auto ws = CCDirector::get()->getWinSize();
        clickTimes.clear();
        totalTime = 0.f;
        fpsLabel = CCLabelBMFont::create("FPS: 0", "bigFont.fnt");
        fpsLabel->setScale(0.35f);
        fpsLabel->setOpacity(180);
        fpsLabel->setColor({0,255,0});
        fpsLabel->setAnchorPoint({1.f, 1.f});
        fpsLabel->setPosition({ ws.width - 10.f, ws.height - 10.f });
        fpsLabel->setZOrder(1000);
        fpsLabel->setVisible(true);
        this->addChild(fpsLabel);
        cpsLabel = CCLabelBMFont::create("CPS: 0", "bigFont.fnt");
        cpsLabel->setScale(0.35f);
        cpsLabel->setOpacity(180);
        cpsLabel->setColor({0,255,255});
        cpsLabel->setAnchorPoint({1.f, 1.f});
        cpsLabel->setPosition({ ws.width - 10.f, ws.height - 28.f });
        cpsLabel->setZOrder(1000);
        cpsLabel->setVisible(true);
        this->addChild(cpsLabel);
        return true;
    }
    void update(float dt) {
        PlayLayer::update(dt);
        if (!isEnabled()) return;
        totalTime += dt;
        if (fpsLabel) {
            static float t = 0; t += dt;
            if (t >= 0.2f) {
                t = 0;
                int fps = (int)(1.0f / CCDirector::get()->getDeltaTime());
                if (fps > 240) fps = 240; if (fps < 0) fps = 0;
                fpsLabel->setString(fmt::format("FPS: {}", fps).c_str());
                fpsLabel->setVisible(isFPS);
                if (fps >= 50) fpsLabel->setColor({0,255,0});
                else if (fps >= 30) fpsLabel->setColor({255,220,0});
                else fpsLabel->setColor({255,0,0});
                while (!clickTimes.empty() && totalTime - clickTimes.front() > 1.0f) {
                    clickTimes.erase(clickTimes.begin());
                }
                int cps = (int)clickTimes.size();
                if (cpsLabel) {
                    cpsLabel->setString(fmt::format("CPS: {}", cps).c_str());
                    cpsLabel->setVisible(isFPS);
                    if (cps >= 8) cpsLabel->setColor({0,255,0});
                    else if (cps >= 4) cpsLabel->setColor({255,220,0});
                    else cpsLabel->setColor({0,255,255});
                }
            }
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
        lastGroundFrames = 999;
        PlayLayer::resetLevel();
    }
    void levelComplete() {
        Notification::create(fmt::format("LEVEL COMPLETE! Frame Perfect: {}x | Jumps: {}", framePerfect, totalJumps).c_str(), NotificationIcon::Success)->show();
        PlayLayer::levelComplete();
    }
    void toggleULDM() {
        isULDM = !isULDM;
        if (isULDM) {
            if (this->m_groundLayer) this->m_groundLayer->setVisible(false);
            Notification::create("ULDM ON - FPS Naik!", NotificationIcon::Success)->show();
        } else {
            if (this->m_groundLayer) this->m_groundLayer->setVisible(true);
            Notification::create("ULDM OFF!", NotificationIcon::Success)->show();
        }
    }
    void toggleNoclip() {
        isNoclip = !isNoclip;
        Notification::create(isNoclip ? "NOCLIP ON!" : "NOCLIP OFF", NotificationIcon::Success)->show();
    }
    void keyDown(enumKeyCodes key, double timestamp) {
        if (!isEnabled()) { PlayLayer::keyDown(key, timestamp); return; }
        int k = (int)key;
        totalClicks++;
        clickTimes.push_back(totalTime);
        if (k == getKey("keybind-jump")) {
            totalJumps++;
            if (lastGroundFrames <= 2) {
                framePerfect++;
            }
            lastGroundFrames = 999;
            if (this->m_player1) this->m_player1->pushButton(PlayerButton::Jump);
            return;
        }
        if (k == getKey("keybind-jump-p2")) {
            totalJumps++;
            if (this->m_player2) this->m_player2->pushButton(PlayerButton::Jump);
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
            if (this->m_isPracticeMode) { this->removeCheckpoint(false); Notification::create("Checkpoint dihapus!", NotificationIcon::Success)->show(); }
            return;
        }
        if (k == getKey("keybind-practice")) {
            this->togglePracticeMode(!this->m_isPracticeMode);
            Notification::create(this->m_isPracticeMode ? "Practice ON" : "Practice OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-restart")) { this->resetLevel(); return; }
        if (k == getKey("keybind-pause")) { this->pauseGame(false); return; }
        if (k == getKey("keybind-hide-ui")) {
            isHidden = !isHidden;
            if (this->m_uiLayer) this->m_uiLayer->setVisible(!isHidden);
            if (this->m_progressBar) this->m_progressBar->setVisible(!isHidden);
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
            Notification::create(isHitbox ? "Hitbox ON!" : "Hitbox OFF", NotificationIcon::Success)->show();
            return;
        }
        if (k == getKey("keybind-fps")) {
            isFPS = !isFPS;
            if (fpsLabel) fpsLabel->setVisible(isFPS);
            if (cpsLabel) cpsLabel->setVisible(isFPS);
            Notification::create(isFPS ? "FPS / CPS ON!" : "FPS / CPS OFF", NotificationIcon::Success)->show();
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
            totalJumps = 0; framePerfect = 0; totalClicks = 0; clickTimes.clear();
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
        isULDM = false; isHitbox = false; isFPS = true; isAutoCP = false; isAutoRestart = false;
        totalJumps = 0; framePerfect = 0; totalClicks = 0; clickTimes.clear();
        CCDirector::get()->getScheduler()->setTimeScale(1.0f);
        PlayLayer::onQuit();
    }
};
$on_mod(Loaded) {
    log::info("Custom Keybind V2 loaded!");
}
