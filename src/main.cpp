#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/TextInput.hpp>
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
static bool cheating() { return on("instant-complete") || on("noclip") || on("no-spikes") || on("jumphack") || on("hitboxes") || speed() != 1.f; }

class ChestPopup : public geode::Popup {
protected:
    bool setup(int id, IconType type) {
        if (!Popup::init(260.f, 220.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({38, 16, 78});
        this->setTitle("Golden Chest", "goldFont.fnt", .8f);

        ccColor4F gold{1.f, .76f, .15f, 1.f};
        ccColor4F dark{.45f, .25f, .02f, 1.f};

        auto base = CCDrawNode::create();
        CCPoint body[] = {{-55.f, 0.f}, {55.f, 0.f}, {55.f, 50.f}, {-55.f, 50.f}};
        base->drawPolygon(body, 4, gold, 3.f, dark);
        CCPoint lock[] = {{-9.f, 26.f}, {9.f, 26.f}, {9.f, 46.f}, {-9.f, 46.f}};
        base->drawPolygon(lock, 4, dark, 1.f, dark);
        base->setPosition({130.f, 30.f});
        m_mainLayer->addChild(base, 2);

        auto lid = CCDrawNode::create();
        CCPoint top[] = {{-58.f, 0.f}, {58.f, 0.f}, {44.f, 26.f}, {-44.f, 26.f}};
        lid->drawPolygon(top, 4, gold, 3.f, dark);
        lid->setPosition({130.f, 80.f});
        m_mainLayer->addChild(lid, 3);

        auto icon = SimplePlayer::create(0);
        icon->updatePlayerFrame(id, type);
        icon->setPosition({130.f, 55.f});
        icon->setScale(0.f);
        m_mainLayer->addChild(icon, 1);

        lid->runAction(CCSequence::create(CCDelayTime::create(.7f),
            CCEaseBackOut::create(CCMoveBy::create(.5f, {-55.f, 35.f})), nullptr));
        lid->runAction(CCSequence::create(CCDelayTime::create(.7f),
            CCRotateBy::create(.5f, -30.f), nullptr));
        icon->runAction(CCSequence::create(CCDelayTime::create(.9f),
            CCEaseBackOut::create(CCMoveTo::create(.7f, {130.f, 145.f})), nullptr));
        icon->runAction(CCSequence::create(CCDelayTime::create(.9f),
            CCScaleTo::create(.7f, 1.6f), nullptr));
        return true;
    }

public:
    static ChestPopup* create(int id, IconType type) {
        auto popup = new ChestPopup();
        if (popup->setup(id, type)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

static constexpr std::pair<char const*, IconType> modes[] = {
    {"Cube", IconType::Cube}, {"Ship", IconType::Ship}, {"Ball", IconType::Ball},
    {"UFO", IconType::Ufo}, {"Wave", IconType::Wave}, {"Robot", IconType::Robot},
    {"Spider", IconType::Spider}, {"Swing", IconType::Swing}, {"Jetpack", IconType::Jetpack}
};

static void equipIcon(int id, IconType type) {
    auto gm = GameManager::get();
    gm->unlockIcon(id, type);
    switch (type) {
        case IconType::Cube: gm->setPlayerFrame(id); break;
        case IconType::Ship: gm->setPlayerShip(id); break;
        case IconType::Ball: gm->setPlayerBall(id); break;
        case IconType::Ufo: gm->setPlayerBird(id); break;
        case IconType::Wave: gm->setPlayerDart(id); break;
        case IconType::Robot: gm->setPlayerRobot(id); break;
        case IconType::Spider: gm->setPlayerSpider(id); break;
        case IconType::Swing: gm->setPlayerSwing(id); break;
        case IconType::Jetpack: gm->setPlayerJetpack(id); break;
        default: break;
    }
}

class SkinPopup : public geode::Popup {
protected:
    TextInput* m_input = nullptr;
    CCLabelBMFont* m_mode = nullptr;
    CCLabelBMFont* m_status = nullptr;
    int m_index = 0;

    bool init() override {
        if (!Popup::init(280.f, 200.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({38, 16, 78});
        this->setTitle("Skins", "goldFont.fnt", .8f);

        m_mode = CCLabelBMFont::create("", "goldFont.fnt");
        m_mode->setScale(.7f);
        m_mode->setPosition({140.f, 145.f});
        m_mainLayer->addChild(m_mode);

        m_input = TextInput::create(140.f, "Number");
        m_input->setCommonFilter(CommonFilter::Uint);
        m_input->setPosition({140.f, 108.f});
        m_mainLayer->addChild(m_input);

        m_status = CCLabelBMFont::create("", "bigFont.fnt");
        m_status->setScale(.45f);
        m_status->setPosition({140.f, 73.f});
        m_mainLayer->addChild(m_status);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);
        this->addArrow(menu, "<", 55.f, -1);
        this->addArrow(menu, ">", 225.f, 1);
        auto get = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Get"),
            [this](CCMenuItemSpriteExtra*) { this->take(); });
        get->setPosition({140.f, 33.f});
        menu->addChild(get);
        this->change(0);
        return true;
    }

    void addArrow(CCMenu* menu, char const* text, float x, int step) {
        auto button = CCMenuItemExt::createSpriteExtra(ButtonSprite::create(text),
            [this, step](CCMenuItemSpriteExtra*) { this->change(step); });
        button->setPosition({x, 145.f});
        menu->addChild(button);
    }

    void change(int step) {
        m_index = (m_index + step + 9) % 9;
        m_mode->setString(modes[m_index].first);
        int count = GameManager::get()->countForType(modes[m_index].second);
        m_status->setString(fmt::format("1 - {}", count).c_str());
    }

    void take() {
        auto type = modes[m_index].second;
        int count = GameManager::get()->countForType(type);
        int id = numFromString<int>(m_input->getString()).unwrapOr(0);
        if (id < 1 || id > count) {
            m_status->setString(fmt::format("Only 1 - {}", count).c_str());
            return;
        }
        equipIcon(id, type);
        ChestPopup::create(id, type)->show();
    }

public:
    static SkinPopup* create() {
        auto popup = new SkinPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class BonusPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_status = nullptr;

    bool init() override {
        if (!Popup::init(280.f, 170.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({38, 16, 78});
        this->setTitle("Orbs and Keys", "goldFont.fnt", .8f);

        m_status = CCLabelBMFont::create("", "bigFont.fnt");
        m_status->setScale(.4f);
        m_status->setPosition({140.f, 100.f});
        m_mainLayer->addChild(m_status);
        this->refresh();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);
        this->addButton(menu, "+1000 Orbs", 75.f, "14", 1000);
        this->addButton(menu, "+10 Keys", 205.f, "21", 10);
        return true;
    }

    void refresh() {
        auto stats = GameStatsManager::sharedState();
        m_status->setString(fmt::format("Orbs {}  Keys {}",
            stats->getStat("14"), stats->getStat("21")).c_str());
    }

    void addButton(CCMenu* menu, char const* text, float x, char const* stat, int amount) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(.65f);
        auto button = CCMenuItemExt::createSpriteExtra(sprite,
            [this, stat, amount](CCMenuItemSpriteExtra*) {
                GameStatsManager::sharedState()->incrementStat(stat, amount);
                GameManager::get()->save(false);
                this->refresh();
            });
        button->setPosition({x, 45.f});
        menu->addChild(button);
    }

public:
    static BonusPopup* create() {
        auto popup = new BonusPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

static void applyFps() {
    int fps = static_cast<int>(Mod::get()->getSavedValue<int>("fps", 0));
    if (fps > 0) CCDirector::get()->setAnimationInterval(1.0 / fps);
}

class FpsPopup : public geode::Popup {
protected:
    TextInput* m_input = nullptr;
    CCLabelBMFont* m_status = nullptr;

    bool init() override {
        if (!Popup::init(260.f, 170.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({38, 16, 78});
        this->setTitle("FPS", "goldFont.fnt", .8f);

        m_input = TextInput::create(140.f, "30 - 360");
        m_input->setCommonFilter(CommonFilter::Uint);
        m_input->setPosition({130.f, 105.f});
        m_mainLayer->addChild(m_input);

        int fps = Mod::get()->getSavedValue<int>("fps", 0);
        m_status = CCLabelBMFont::create(
            fps ? fmt::format("Now: {}", fps).c_str() : "Now: game default", "bigFont.fnt");
        m_status->setScale(.45f);
        m_status->setPosition({130.f, 70.f});
        m_mainLayer->addChild(m_status);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);
        auto button = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Set"),
            [this](CCMenuItemSpriteExtra*) {
                int value = numFromString<int>(m_input->getString()).unwrapOr(0);
                if (value < 30 || value > 360) {
                    m_status->setString("Only 30 - 360");
                    return;
                }
                Mod::get()->setSavedValue<int>("fps", value);
                applyFps();
                m_status->setString(fmt::format("Now: {}", value).c_str());
            });
        button->setPosition({130.f, 32.f});
        menu->addChild(button);
        return true;
    }

public:
    static FpsPopup* create() {
        auto popup = new FpsPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class MMPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override {
        if (!Popup::init(440.f, 290.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({38, 16, 78});
        this->setTitle("NUR.XACK", "goldFont.fnt", .9f);

        auto logo = createModLogo(Mod::get());
        logo->setScale(34.f / logo->getContentWidth());
        logo->setPosition({405.f, 263.f});
        m_mainLayer->addChild(logo);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        static constexpr std::pair<char const*, char const*> items[] = {
            {"noclip", "Noclip"}, {"no-spikes", "No Spikes"},
            {"jumphack", "Jump Hack"}, {"auto-practice", "Auto Practice"},
            {"hitboxes", "Hitboxes"}, {"hide-player", "Hide Player"},
            {"no-death-effect", "No Death FX"}, {"no-shake", "No Shake"},
            {"hide-attempts", "Hide Attempts"}, {"hide-progress", "Hide Progress"},
            {"info-label", "Info Label"}, {"click-counter", "Click Counter"},
            {"unlock-icons", "Unlock Icons"}, {"no-wave-trail", "No Wave Trail"},
            {"solid-wave", "Solid Wave"}, {"total-attempts", "Total Attempts"},
            {"instant-complete", "Instant Complete"}
        };
        int i = 0;
        for (auto [key, name] : items) {
            float x = 28.f + (i % 3) * 142.f;
            float y = 232.f - (i / 3) * 28.f;
            auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(.65f,
                [key](CCMenuItemToggler* t) {
                    Mod::get()->setSettingValue<bool>(key, !t->isToggled());
                });
            toggle->toggle(on(key));
            toggle->setPosition({x, y});
            menu->addChild(toggle);

            auto label = CCLabelBMFont::create(name, "bigFont.fnt");
            label->setAnchorPoint({0.f, .5f});
            label->limitLabelWidth(105.f, .38f, .1f);
            label->setColor(i % 3 == 1 ? ccColor3B{80, 220, 255} : ccColor3B{255, 205, 60});
            label->setPosition({x + 18.f, y});
            m_mainLayer->addChild(label);
            i++;
        }

        m_speedLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_speedLabel->setScale(.65f);
        m_speedLabel->setPosition({220.f, 28.f});
        m_mainLayer->addChild(m_speedLabel);
        this->addSpeedButton(menu, "-", 130.f, -.1);
        this->addSpeedButton(menu, "+", 310.f, .1);
        this->changeSpeed(0.0);

        auto fpsSprite = ButtonSprite::create("FPS");
        fpsSprite->setScale(.55f);
        auto fpsButton = CCMenuItemExt::createSpriteExtra(fpsSprite,
            [](CCMenuItemSpriteExtra*) { FpsPopup::create()->show(); });
        fpsButton->setPosition({60.f, 263.f});
        menu->addChild(fpsButton);

        auto wave = ButtonSprite::create("Skins");
        wave->setScale(.6f);
        auto waveButton = CCMenuItemExt::createSpriteExtra(wave,
            [](CCMenuItemSpriteExtra*) { SkinPopup::create()->show(); });
        waveButton->setPosition({55.f, 28.f});
        menu->addChild(waveButton);

        auto bonus = ButtonSprite::create("Bonus");
        bonus->setScale(.6f);
        auto bonusButton = CCMenuItemExt::createSpriteExtra(bonus,
            [](CCMenuItemSpriteExtra*) { BonusPopup::create()->show(); });
        bonusButton->setPosition({385.f, 28.f});
        menu->addChild(bonusButton);
        return true;
    }

    void addSpeedButton(CCMenu* menu, char const* text, float x, double step) {
        auto button = CCMenuItemExt::createSpriteExtra(ButtonSprite::create(text),
            [this, step](CCMenuItemSpriteExtra*) { this->changeSpeed(step); });
        button->setPosition({x, 28.f});
        menu->addChild(button);
    }

    void changeSpeed(double step) {
        double value = std::clamp(Mod::get()->getSettingValue<double>("speed") + step, .1, 5.0);
        value = std::round(value * 10.0) / 10.0;
        Mod::get()->setSettingValue<double>("speed", value);
        m_speedLabel->setString(fmt::format("Speed x{:.1f}", value).c_str());
    }

public:
    static MMPopup* create() {
        auto popup = new MMPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

static CCMenuItemSpriteExtra* menuButton(CCObject* target, SEL_MenuHandler handler) {
    auto logo = createModLogo(Mod::get());
    logo->setScale(38.f / logo->getContentWidth());
    auto holder = CCNode::create();
    holder->setContentSize({38.f, 38.f});
    logo->setPosition({19.f, 19.f});
    holder->addChild(logo);
    return CCMenuItemSpriteExtra::create(holder, target, handler);
}

class $modify(MMMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applyFps();
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(menuButton(this, menu_selector(MMMenu::onMega)));
            menu->updateLayout();
        }
        return true;
    }
    void onMega(CCObject*) { MMPopup::create()->show(); }
};

class $modify(MMPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // своё меню, чтобы другие моды не прятали кнопку
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto button = menuButton(this, menu_selector(MMPause::onMega));
        button->setPosition({36.f, CCDirector::get()->getWinSize().height * .465f});
        menu->addChild(button);
        this->addChild(menu, 100);
    }
    void onMega(CCObject*) { MMPopup::create()->show(); }
};

class $modify(MMPlay, PlayLayer) {
    struct Fields {
        bool tainted = false;
        int noclipHits = 0;
        bool hidden = false;
        int clicks = 0;
        int frames = 0;
        int badFrames = 0;
        bool hitNow = false;
        bool instantDone = false;
        float frameTime = 0.f;
        CCLabelBMFont* label = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
    if (!PlayLayer::init(level, dontCreateObjects)) return false;
        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({4.f, CCDirector::get()->getWinSize().height - 4.f});
        label->setScale(.3f);
        label->setOpacity(180);
        m_uiLayer->addChild(label, 100);
        m_fields->label = label;
        applyFps();
        label->setColor({255, 215, 90});
        if (on("auto-practice")) this->togglePracticeMode(true);
        return true;
    }

    void resetLevel() {
        m_fields->tainted = cheating();
        m_fields->noclipHits = 0;
        m_fields->clicks = 0;
        m_fields->frames = 0;
        m_fields->badFrames = 0;
        m_fields->hitNow = false;
        m_fields->instantDone = false;
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();
        if (cheating()) f->tainted = true;

        // точность noclip: доля кадров без касаний
        if (!m_hasCompletedLevel) {
            f->frames++;
            if (f->hitNow) f->badFrames++;
            f->hitNow = false;
        }

        if (on("jumphack")) {
            if (m_player1) m_player1->m_isOnGround = true;
            if (m_player2) m_player2->m_isOnGround = true;
        }
        if (on("hitboxes") && m_debugDrawNode) {
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        }
        if (m_attemptLabel && on("hide-attempts")) m_attemptLabel->setVisible(false);
        if (on("hide-progress")) {
            if (m_progressBar) m_progressBar->setVisible(false);
            if (m_percentageLabel) m_percentageLabel->setVisible(false);
        }
        if (on("no-wave-trail")) {
            if (m_player1 && m_player1->m_waveTrail) m_player1->m_waveTrail->setVisible(false);
            if (m_player2 && m_player2->m_waveTrail) m_player2->m_waveTrail->setVisible(false);
        }
        if (on("solid-wave")) {
            if (m_player1 && m_player1->m_waveTrail) m_player1->m_waveTrail->m_isSolid = true;
            if (m_player2 && m_player2->m_waveTrail) m_player2->m_waveTrail->m_isSolid = true;
        }
        if (on("total-attempts") && m_attemptLabel && m_level) {
            m_attemptLabel->setString(
                fmt::format("Attempt {}", m_level->m_attempts.value()).c_str());
        }
        // один раз за попытку, прогресс не засчитывается
        if (on("instant-complete") && !m_hasCompletedLevel && !f->instantDone && f->frames > 30) {
            f->instantDone = true;
            f->tainted = true;
            this->levelComplete();
            return;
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
            if ((on("noclip") || on("no-spikes")) && f->frames > 0) {
                std::string text = f->label->getString();
                text += fmt::format(" | acc {:.2f}%", 100.0 * (f->frames - f->badFrames) / f->frames);
                f->label->setString(text.c_str());
            }
            {
                float frame = CCDirector::get()->getDeltaTime();
     
                if (frame > 0.f) {
                    f->frameTime = f->frameTime > 0.f ? f->frameTime * .95f + frame * .05f : frame;
                    std::string text = f->label->getString();
                    text += fmt::format(" | fps {:.0f}", 1.f / f->frameTime);
                    f->label->setString(text.c_str());
                }
            }
            if (on("click-counter")) {
                std::string text = f->label->getString();
                text += fmt::format(" | clicks {}", f->clicks);
                f->label->setString(text.c_str());
            }
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike && on("noclip")) {
            m_fields->tainted = true;
            m_fields->noclipHits++;
            m_fields->hitNow = true;
            return;
        }
        if (on("no-spikes") && object && object != m_anticheatSpike &&
            (object->m_objectType == GameObjectType::Hazard ||
             object->m_objectType == GameObjectType::AnimatedHazard)) {
            m_fields->tainted = true;
            m_fields->hitNow = true;
            return;
        }
        bool wasTest = m_isTestMode;
        if (m_fields->tainted) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = wasTest;
    }

    void countClick() { m_fields->clicks++; }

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
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        auto play = PlayLayer::get();
        if (down && play && static_cast<GJBaseGameLayer*>(play) == this)
            static_cast<MMPlay*>(play)->countClick();
    }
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
