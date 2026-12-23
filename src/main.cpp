#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
using namespace geode::prelude;
static int getKey(const char* id) { return (int)Mod::get()->getSettingValue<int64_t>(id); }
static bool isEnabled() { return Mod::get()->getSettingValue<bool>("enable-custom"); }
class $modify(CustomKeybindOnly, PlayLayer) {
    void keyDown(enumKeyCodes key, double timestamp) {
        if (!isEnabled()) { PlayLayer::keyDown(key, timestamp); return; }
        int k = (int)key;
        if (k == getKey("keybind-jump")) {
            if (this->m_player1) this->m_player1->pushButton(PlayerButton::Jump);
            return;
        }
        if (k == getKey("keybind-jump-p2")) {
            if (this->m_player2) this->m_player2->pushButton(PlayerButton::Jump);
            return;
        }
        if (k == getKey("keybind-left")) {
            if (this->m_player1) this->m_player1->pushButton(PlayerButton::Left);
            return;
        }
        if (k == getKey("keybind-right")) {
            if (this->m_player1) this->m_player1->pushButton(PlayerButton::Right);
            return;
        }
        if (k == getKey("keybind-checkpoint")) {
            if (this->m_isPracticeMode) this->createCheckpoint();
            return;
        }
        if (k == getKey("keybind-del-checkpoint")) {
            if (this->m_isPracticeMode) this->removeCheckpoint(false);
            return;
        }
        if (k == getKey("keybind-practice")) {
            this->togglePracticeMode(!this->m_isPracticeMode);
            return;
        }
        if (k == getKey("keybind-restart")) {
            this->resetLevel();
            return;
        }
        if (k == getKey("keybind-pause")) {
            this->pauseGame(false);
            return;
        }
        if (k == getKey("keybind-hide-ui")) {
            if (this->m_uiLayer) this->m_uiLayer->setVisible(!this->m_uiLayer->isVisible());
            if (this->m_progressBar) this->m_progressBar->setVisible(!this->m_progressBar->isVisible());
            return;
        }
        PlayLayer::keyDown(key, timestamp);
    }
    void keyUp(enumKeyCodes key, double timestamp) {
        if (!isEnabled()) { PlayLayer::keyUp(key, timestamp); return; }
        int k = (int)key;
        if (k == getKey("keybind-jump")) {
            if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Jump);
            return;
        }
        if (k == getKey("keybind-jump-p2")) {
            if (this->m_player2) this->m_player2->releaseButton(PlayerButton::Jump);
            return;
        }
        if (k == getKey("keybind-left")) {
            if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Left);
            return;
        }
        if (k == getKey("keybind-right")) {
            if (this->m_player1) this->m_player1->releaseButton(PlayerButton::Right);
            return;
        }
        PlayLayer::keyUp(key, timestamp);
    }
};
$on_mod(Loaded) {
    log::info("Custom Keybind Only loaded!");
}
