#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

static bool on(char const* key) { return Mod::get()->getSettingValue<bool>(key); }
static float speed() { return static_cast<float>(Mod::get()->getSettingValue<double>("speed")); }
static bool cheating() { return on("noclip") || on("jumphack") || on("hitboxes") || speed() != 1.f; }

static CCMenuItemSpriteExtra* menuButton(CCObject* target, SEL_MenuHandler handler) {
    auto sprite = ButtonSprite::create("MM");
    sprite->setScale(.7f);
    return CCMenuItemSpriteExtra::create(sprite, target, handler);
}

class $modify(MMMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(menuButton(this, menu_selector(MMMenu::onMega)));
            menu->updateLayout();
        }
        return true;
    }
    void onMega(CCObject*) { openSettingsPopup(Mod::get()); }
};

class $modify(MMPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(menuButton(this, menu_selector(MMPause::onMega)));
            menu->updateLayout();
        }
    }
    void onMega(CCObject*) { openSettingsPopup(Mod::get()); }
};

class $modify(MMPlay, PlayLayer) {
    struct Fields {
        bool tainted = false;
        int noclipHits = 0;
        bool hidden = false;
        CCLabelBMFont* label = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({4.f, CCDirector::get()->getWinSize().height - 4.f});
        label->setScale(.3f);
        label->setOpacity(180);
        m_uiLayer->addChild(label, 100);
        m_fields->label = label;
        return true;
    }

    void resetLevel() {
        m_fields->tainted = cheating();
        m_fields->noclipHits = 0;
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();
        if (cheating()) f->tainted = true;

        if (on("jumphack")) {
            if (m_player1) m_player1->m_isOnGround = true;
            if (m_player2) m_player2->m_isOnGround = true;
        }
        if (on("hitboxes") && m_debugDrawNode) {
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        }
        bool hide = on("hide-player");
        if (hide || f->hidden) {
            if (m_player1) m_player1->setVisible(!hide);
            if (m_player2) m_player2->setVisible(!hide);
            f->hidden = hide;
        }
        if (f->label) {
            f->label->setVisible(on("info-label"));
            f->label->setString(fmt::format("{:.2f}% | x{:.2f} | hits {}{}",
                this->getCurrentPercent(), speed(), f->noclipHits,
                f->tainted ? " | SAFE MODE" : "").c_str());
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike && on("noclip")) {
            m_fields->tainted = true;
            m_fields->noclipHits++;
            return;
        }
        bool wasTest = m_isTestMode;
        if (m_fields->tainted) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = wasTest;
    }

    void levelComplete() {
        bool wasTest = m_isTestMode;
        if (m_fields->tainted || cheating()) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTest;
    }
};

class $modify(PlayerObject) {
    void playDeathEffect() {
        if (!on("no-death-effect")) PlayerObject::playDeathEffect();
    }
};

class $modify(GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (!on("no-shake")) GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return on("unlock-icons") || GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        return on("unlock-icons") || GameManager::isColorUnlocked(id, type);
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        CCScheduler::update(PlayLayer::get() ? dt * speed() : dt);
    }
};
