#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

enum class MenuTab {
    Chaos,
    Other,
    Scripts
};

struct MenuState {
    bool openOnLaunch = true;
    bool closedByUser = false;
    bool minimized = false;
    MenuTab activeTab = MenuTab::Chaos;

    // Вкладка Chaos
    bool freeRoam = false;       // Только для ПК (GEODE_IS_DESKTOP)
    float speedhackValue = 1.0f;
    bool ignoreDamage = false;
    bool noclip = false;

    // Вкладка Other
    bool unlockAllIcons = false;
    bool rainbowBg = false;
    bool onDeathEndLevel = false;
    int targetFps = 60;
    bool safeMode = true;

    // Счётчики для верхней панели
    int cps = 0;
    float rainbowHue = 0.f;
};

static MenuState g_state;

class GDMenuOverlay : public CCLayer {
protected:
    CCNode* m_window = nullptr;
    CCNode* m_body = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCNode* m_chaosTabContent = nullptr;
    CCNode* m_otherTabContent = nullptr;
    CCNode* m_scriptsTabContent = nullptr;
    CCInputNode* m_speedInput = nullptr;
    CCInputNode* m_fpsInput = nullptr;

public:
    static GDMenuOverlay* create() {
        auto ret = new GDMenuOverlay();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        this->setZOrder(999);

        // Контейнер окна
        m_window = CCNode::create();
        m_window->setPosition({ winSize.width * 0.5f - 190.f, winSize.height * 0.5f + 135.f });
        this->addChild(m_window);

        // Фон окна и рамка в духе скетча
        auto bg = CCLayerColor::create({ 255, 255, 255, 245 }, 380.f, 270.f);
        bg->setPosition({ 0.f, -270.f });
        m_window->addChild(bg);

        // Шапка
        auto headerBg = CCLayerColor::create({ 235, 235, 235, 255 }, 380.f, 28.f);
        headerBg->setPosition({ 0.f, -28.f });
        m_window->addChild(headerBg);

        auto title = CCLabelBMFont::create("gd menu by круто.ы on youtube", "bigFont.fnt");
        title->setScale(0.42f);
        title->setColor({ 0, 0, 0 });
        title->setAnchorPoint({ 0.f, 0.5f });
        title->setPosition({ 10.f, -14.f });
        m_window->addChild(title);

        // Кнопка свернуть (-)
        auto minSpr = CCSprite::createWithSpriteFrameName("GJ_minusBtn_001.png");
        if (!minSpr) minSpr = CCSprite::create();
        auto minBtn = CCMenuItemSpriteExtra::create(
            minSpr, this, menu_selector(GDMenuOverlay::onMinimize)
        );
        minBtn->setPosition({ 335.f, -14.f });

        // Кнопка закрыть (x)
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        if (!closeSpr) closeSpr = CCSprite::create();
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(GDMenuOverlay::onClose)
        );
        closeBtn->setPosition({ 362.f, -14.f });

        auto topMenu = CCMenu::create(minBtn, closeBtn, nullptr);
        topMenu->setPosition({ 0.f, 0.f });
        m_window->addChild(topMenu);

        // Основное тело окна (скрывается при нажатии на "-")
        m_body = CCNode::create();
        m_window->addChild(m_body);

        buildTabs();
        buildStatusBar();
        buildChaosTab();
        buildOtherTab();
        buildScriptsTab();
        refreshTabVisibility();
        updateStatusText();

        this->schedule(schedule_selector(GDMenuOverlay::updateTick), 0.05f);
        return true;
    }

    void buildTabs() {
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_body->addChild(menu);

        auto makeTabBtn = [&](const char* text, float x, SEL_MenuHandler cb) {
            auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
            lbl->setScale(0.45f);
            lbl->setColor({ 0, 0, 0 });
            auto btn = CCMenuItemSpriteExtra::create(lbl, this, cb);
            btn->setPosition({ x, -44.f });
            menu->addChild(btn);
        };

        makeTabBtn("chaos", 45.f, menu_selector(GDMenuOverlay::onTabChaos));
        makeTabBtn("other", 125.f, menu_selector(GDMenuOverlay::onTabOther));
        makeTabBtn("scripts", 215.f, menu_selector(GDMenuOverlay::onTabScripts));

        auto devLbl = CCLabelBMFont::create("in development...", "chatFont.fnt");
        devLbl->setScale(0.65f);
        devLbl->setColor({ 80, 80, 80 });
        devLbl->setAnchorPoint({ 0.f, 0.5f });
        devLbl->setPosition({ 260.f, -44.f });
        m_body->addChild(devLbl);
    }

    void buildStatusBar() {
        m_statusLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_statusLabel->setScale(0.75f);
        m_statusLabel->setColor({ 0, 0, 0 });
        m_statusLabel->setAnchorPoint({ 0.f, 0.5f });
        m_statusLabel->setPosition({ 10.f, -68.f });
        m_body->addChild(m_statusLabel);
    }

    void buildChaosTab() {
        m_chaosTabContent = CCNode::create();
        m_body->addChild(m_chaosTabContent);

        auto lblFr = CCLabelBMFont::create("free roam (only PC)", "bigFont.fnt");
        lblFr->setScale(0.42f);
        lblFr->setColor({ 0, 0, 0 });
        lblFr->setAnchorPoint({ 0.f, 0.5f });
        lblFr->setPosition({ 15.f, -95.f });
        m_chaosTabContent->addChild(lblFr);

        auto hintFr = CCLabelBMFont::create("you can move freely on the\nbuttons W A S D", "chatFont.fnt");
        hintFr->setScale(0.55f);
        hintFr->setColor({ 50, 50, 50 });
        hintFr->setAnchorPoint({ 0.f, 0.5f });
        hintFr->setPosition({ 220.f, -105.f });
        m_chaosTabContent->addChild(hintFr);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_chaosTabContent->addChild(menu);

        auto addOnOff = [&](float y, SEL_MenuHandler onCb, SEL_MenuHandler offCb) {
            auto onLbl = CCLabelBMFont::create("on", "bigFont.fnt");
            onLbl->setScale(0.45f);
            onLbl->setColor({ 0, 140, 0 });
            auto onBtn = CCMenuItemSpriteExtra::create(onLbl, this, onCb);
            onBtn->setPosition({ 55.f, y });

            auto offLbl = CCLabelBMFont::create("off", "bigFont.fnt");
            offLbl->setScale(0.45f);
            offLbl->setColor({ 180, 0, 0 });
            auto offBtn = CCMenuItemSpriteExtra::create(offLbl, this, offCb);
            offBtn->setPosition({ 145.f, y });

            menu->addChild(onBtn);
            menu->addChild(offBtn);
        };

        addOnOff(-120.f, menu_selector(GDMenuOverlay::onFreeRoamOn), menu_selector(GDMenuOverlay::onFreeRoamOff));

        auto shLbl = CCLabelBMFont::create("speedhack", "bigFont.fnt");
        shLbl->setScale(0.42f);
        shLbl->setColor({ 0, 0, 0 });
        shLbl->setAnchorPoint({ 0.f, 0.5f });
        shLbl->setPosition({ 15.f, -145.f });
        m_chaosTabContent->addChild(shLbl);

        m_speedInput = CCInputNode::create(110.f, 24.f, "number here...", "bigFont.fnt");
        m_speedInput->setPosition({ 75.f, -168.f });
        m_speedInput->setString("1.0");
        m_chaosTabContent->addChild(m_speedInput);

        auto setShLbl = CCLabelBMFont::create("set", "bigFont.fnt");
        setShLbl->setScale(0.42f);
        setShLbl->setColor({ 0, 0, 0 });
        auto setShBtn = CCMenuItemSpriteExtra::create(setShLbl, this, menu_selector(GDMenuOverlay::onSetSpeed));
        setShBtn->setPosition({ 155.f, -168.f });
        menu->addChild(setShBtn);

        auto dmgLbl = CCLabelBMFont::create("ignore damage", "bigFont.fnt");
        dmgLbl->setScale(0.42f);
        dmgLbl->setColor({ 0, 0, 0 });
        dmgLbl->setAnchorPoint({ 0.f, 0.5f });
        dmgLbl->setPosition({ 15.f, -195.f });
        m_chaosTabContent->addChild(dmgLbl);
        addOnOff(-215.f, menu_selector(GDMenuOverlay::onIgnoreDmgOn), menu_selector(GDMenuOverlay::onIgnoreDmgOff));

        auto ncLbl = CCLabelBMFont::create("noclip", "bigFont.fnt");
        ncLbl->setScale(0.42f);
        ncLbl->setColor({ 0, 0, 0 });
        ncLbl->setAnchorPoint({ 0.f, 0.5f });
        ncLbl->setPosition({ 15.f, -238.f });
        m_chaosTabContent->addChild(ncLbl);
        addOnOff(-256.f, menu_selector(GDMenuOverlay::onNoclipOn), menu_selector(GDMenuOverlay::onNoclipOff));
    }

    void buildOtherTab() {
        m_otherTabContent = CCNode::create();
        m_body->addChild(m_otherTabContent);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_otherTabContent->addChild(menu);

        auto addActionBtn = [&](const char* text, float y, SEL_MenuHandler cb) {
            auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
            lbl->setScale(0.42f);
            lbl->setColor({ 0, 0, 0 });
            auto btn = CCMenuItemSpriteExtra::create(lbl, this, cb);
            btn->setPosition({ 95.f, y });
            menu->addChild(btn);
        };

        addActionBtn("unlock all icons", -95.f, menu_selector(GDMenuOverlay::onUnlockIcons));
        addActionBtn("rainbow bg", -120.f, menu_selector(GDMenuOverlay::onRainbowBg));
        addActionBtn("on death=end level", -148.f, menu_selector(GDMenuOverlay::onToggleDeathEnd));

        auto deathHint = CCLabelBMFont::create("If you die, you finish the level.", "chatFont.fnt");
        deathHint->setScale(0.6f);
        deathHint->setColor({ 40, 40, 40 });
        deathHint->setAnchorPoint({ 0.f, 0.5f });
        deathHint->setPosition({ 195.f, -148.f });
        m_otherTabContent->addChild(deathHint);

        auto fpsLbl = CCLabelBMFont::create("fps", "bigFont.fnt");
        fpsLbl->setScale(0.42f);
        fpsLbl->setColor({ 0, 0, 0 });
        fpsLbl->setPosition({ 75.f, -175.f });
        m_otherTabContent->addChild(fpsLbl);

        m_fpsInput = CCInputNode::create(110.f, 24.f, "number here...", "bigFont.fnt");
        m_fpsInput->setPosition({ 75.f, -198.f });
        m_fpsInput->setString(std::to_string(g_state.targetFps));
        m_otherTabContent->addChild(m_fpsInput);

        auto setFpsLbl = CCLabelBMFont::create("set", "bigFont.fnt");
        setFpsLbl->setScale(0.42f);
        setFpsLbl->setColor({ 0, 0, 0 });
        auto setFpsBtn = CCMenuItemSpriteExtra::create(setFpsLbl, this, menu_selector(GDMenuOverlay::onSetFps));
        setFpsBtn->setPosition({ 155.f, -198.f });
        menu->addChild(setFpsBtn);

        auto safeLbl = CCLabelBMFont::create("safe mode", "bigFont.fnt");
        safeLbl->setScale(0.45f);
        safeLbl->setColor({ 0, 0, 0 });
        safeLbl->setPosition({ 75.f, -232.f });
        m_otherTabContent->addChild(safeLbl);

        auto safeHint = CCLabelBMFont::create(
            "If you disable safe mode, you will be able\n"
            "to complete levels and at the end of the\n"
            "level you will not be told that you are\n"
            "using cheats (RISK OF BAN!)",
            "chatFont.fnt"
        );
        safeHint->setScale(0.55f);
        safeHint->setColor({ 50, 50, 50 });
        safeHint->setAnchorPoint({ 0.f, 0.5f });
        safeHint->setPosition({ 155.f, -238.f });
        m_otherTabContent->addChild(safeHint);

        auto onLbl = CCLabelBMFont::create("on", "bigFont.fnt");
        onLbl->setScale(0.45f);
        onLbl->setColor({ 0, 140, 0 });
        auto onBtn = CCMenuItemSpriteExtra::create(onLbl, this, menu_selector(GDMenuOverlay::onSafeOn));
        onBtn->setPosition({ 45.f, -258.f });

        auto offLbl = CCLabelBMFont::create("off", "bigFont.fnt");
        offLbl->setScale(0.45f);
        offLbl->setColor({ 180, 0, 0 });
        auto offBtn = CCMenuItemSpriteExtra::create(offLbl, this, menu_selector(GDMenuOverlay::onSafeOff));
        offBtn->setPosition({ 105.f, -258.f });

        menu->addChild(onBtn);
        menu->addChild(offBtn);
    }

    void buildScriptsTab() {
        m_scriptsTabContent = CCNode::create();
        m_body->addChild(m_scriptsTabContent);

        auto emptyLbl = CCLabelBMFont::create("no scripts here:(", "bigFont.fnt");
        emptyLbl->setScale(0.6f);
        emptyLbl->setColor({ 0, 0, 0 });
        emptyLbl->setPosition({ 190.f, -165.f });
        m_scriptsTabContent->addChild(emptyLbl);
    }

    void refreshTabVisibility() {
        m_chaosTabContent->setVisible(g_state.activeTab == MenuTab::Chaos);
        m_otherTabContent->setVisible(g_state.activeTab == MenuTab::Other);
        m_scriptsTabContent->setVisible(g_state.activeTab == MenuTab::Scripts);
        updateStatusText();
    }

    void updateStatusText() {
        if (!m_statusLabel) return;
        const char* tabName = (g_state.activeTab == MenuTab::Chaos) ? "chaos" :
                              (g_state.activeTab == MenuTab::Other) ? "other" : "scripts";

        bool anyCheat = g_state.freeRoam || g_state.ignoreDamage || g_state.noclip ||
                        g_state.onDeathEndLevel || (g_state.speedhackValue != 1.0f);

        std::string txt = fmt::format(
            "tab:{}  fps:{}  cps:{}  cheats:{}",
            tabName,
            g_state.targetFps,
            g_state.cps,
            anyCheat ? "activate" : "not activate"
        );
        m_statusLabel->setString(txt.c_str());
    }

    void updateTick(float) {
        updateStatusText();
    }

    // Обработчики кнопок окна и вкладок
    void onMinimize(CCObject*) {
        g_state.minimized = !g_state.minimized;
        m_body->setVisible(!g_state.minimized);
    }

    void onClose(CCObject*) {
        g_state.closedByUser = true;
        this->setVisible(false);
    }

    void onTabChaos(CCObject*) {
        g_state.activeTab = MenuTab::Chaos;
        refreshTabVisibility();
    }

    void onTabOther(CCObject*) {
        g_state.activeTab = MenuTab::Other;
        refreshTabVisibility();
    }

    void onTabScripts(CCObject*) {
        g_state.activeTab = MenuTab::Scripts;
        refreshTabVisibility();
    }

    // Chaos
    void onFreeRoamOn(CCObject*) {
#ifdef GEODE_IS_DESKTOP
        g_state.freeRoam = true;
#else
        FLAlertLayer::create("PC Only", "Free roam works only on PC (WASD).", "OK")->show();
#endif
        updateStatusText();
    }
    void onFreeRoamOff(CCObject*) { g_state.freeRoam = false; updateStatusText(); }

    void onSetSpeed(CCObject*) {
        auto parsed = geode::utils::numFromString<float>(m_speedInput->getString());
        if (parsed.isOk() && parsed.unwrap() > 0.f) {
            g_state.speedhackValue = parsed.unwrap();
            // Здесь подключается хук/патч скорости игры
        }
        updateStatusText();
    }

    void onIgnoreDmgOn(CCObject*) { g_state.ignoreDamage = true; updateStatusText(); }
    void onIgnoreDmgOff(CCObject*) { g_state.ignoreDamage = false; updateStatusText(); }

    void onNoclipOn(CCObject*) { g_state.noclip = true; updateStatusText(); }
    void onNoclipOff(CCObject*) { g_state.noclip = false; updateStatusText(); }

    // Other
    void onUnlockIcons(CCObject*) {
        g_state.unlockAllIcons = true;
        auto gsm = GameStatsManager::sharedState();
        for (int i = 1; i <= 200; ++i) {
            gsm->toggleCoins(i, true);
        }
        FLAlertLayer::create("Icons", "Unlock icons triggered!", "OK")->show();
    }

    void onRainbowBg(CCObject*) {
        g_state.rainbowBg = !g_state.rainbowBg;
    }

    void onToggleDeathEnd(CCObject*) {
        g_state.onDeathEndLevel = !g_state.onDeathEndLevel;
        updateStatusText();
    }

    void onSetFps(CCObject*) {
        auto parsed = geode::utils::numFromString<int>(m_fpsInput->getString());
        if (parsed.isOk() && parsed.unwrap() >= 15 && parsed.unwrap() <= 1000) {
            g_state.targetFps = parsed.unwrap();
            CCDirector::sharedDirector()->setAnimationInterval(1.0 / static_cast<double>(g_state.targetFps));
        }
        updateStatusText();
    }

    void onSafeOn(CCObject*) { g_state.safeMode = true; }
    void onSafeOff(CCObject*) { g_state.safeMode = false; }
};

// Показ меню в главном меню
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (g_state.openOnLaunch && !g_state.closedByUser) {
            this->addChild(GDMenuOverlay::create());
        }
        return true;
    }
};

// Показ меню в меню паузы
class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (!g_state.closedByUser) {
            this->addChild(GDMenuOverlay::create());
        }
    }
};

// Логика при входе в уровень, смерти и радужном фоне
class $modify(MyPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* p0, GameObject* p1) {
        if (g_state.ignoreDamage || g_state.noclip) {
            return;
        }
        if (g_state.onDeathEndLevel) {
            this->playEndAnimationToPos({ 0.f, 0.f });
            return;
        }
        PlayLayer::destroyPlayer(p0, p1);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (g_state.rainbowBg) {
            g_state.rainbowHue = fmodf(g_state.rainbowHue + dt * 120.f, 360.f);
            // Перевод HSV в RGB и применение к фону
            ccColor3B col = ccc3(255, 0, 0);
            this->setColor(col);
        }

#ifdef GEODE_IS_DESKTOP
        if (g_state.freeRoam && this->m_player1) {
            float speed = 350.f * dt;
            auto pos = this->m_player1->getPosition();
            if (CCKeyboardDispatcher::get()->getKeyStatus(KEY_W)) pos.y += speed;
            if (CCKeyboardDispatcher::get()->getKeyStatus(KEY_S)) pos.y -= speed;
            if (CCKeyboardDispatcher::get()->getKeyStatus(KEY_A)) pos.x -= speed;
            if (CCKeyboardDispatcher::get()->getKeyStatus(KEY_D)) pos.x += speed;
            this->m_player1->setPosition(pos);
        }
#endif
    }
};
