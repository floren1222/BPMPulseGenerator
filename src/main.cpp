#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EffectGameObject.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

static bool tryParseFloat(std::string const& s, float& out) {
    try {
        size_t idx = 0;
        out = std::stof(s, &idx);
        return idx == s.size();
    }
    catch (...) {
        return false;
    }
}

static bool tryParseInt(std::string const& s, int& out) {
    try {
        size_t idx = 0;
        out = std::stoi(s, &idx);
        return idx == s.size();
    }
    catch (...) {
        return false;
    }
}

static const char* dividerIndexToName(int idx) {
    switch (idx) {
    case 0: return "1/1";
    case 1: return "1/2";
    case 2: return "1/4";
    case 3: return "1/8";
    default: return "1/2";
    }
}

static float dividerIndexToValue(int idx) {
    switch (idx) {
    case 0: return 1.f;
    case 1: return 0.5f;
    case 2: return 0.25f;
    case 3: return 0.125f;
    default: return 0.5f;
    }
}

static const char* targetIndexToName(int idx) {
    switch (idx) {
    case 0: return "BG";
    case 1: return "Ground";
    case 2: return "Line";
    case 3: return "Obj";
    case 4: return "3DL";
    case 5: return "Black";
    default: return "BG";
    }
}

static int targetIndexToColorID(int idx) {
    switch (idx) {
    case 0: return 1000;
    case 1: return 1001;
    case 2: return 1002;
    case 3: return 1;
    case 4: return 1003;
    case 5: return 1004;
    default: return 1000;
    }
}

struct TriggerProfile {
    float bpm = 100.f;
    int count = 64;
    float startX = 300.f;
    float stepMult = 300.f;

    int dividerIndex = 1;
    int targetIndex = 0;

    int r = 255;
    int g = 255;
    int b = 255;

    float fade = 0.10f;
    float hold = 0.20f;
};

class BPMPopup : public Popup {
protected:
    EditorUI* m_editorUI = nullptr;

    TriggerProfile m_a;
    TriggerProfile m_b;
    int m_currentTab = 0;

    TextInput* m_bpmInput = nullptr;
    TextInput* m_countInput = nullptr;
    TextInput* m_startXInput = nullptr;
    TextInput* m_stepInput = nullptr;
    TextInput* m_rInput = nullptr;
    TextInput* m_gInput = nullptr;
    TextInput* m_bInput = nullptr;
    TextInput* m_fadeInput = nullptr;
    TextInput* m_holdInput = nullptr;

    CCLabelBMFont* m_profileLabel = nullptr;
    CCLabelBMFont* m_dividerLabel = nullptr;
    CCLabelBMFont* m_targetLabel = nullptr;
    CCLabelBMFont* m_infoLabel = nullptr;

    cocos2d::CCLayerColor* m_colorPreview = nullptr;

    bool init(EditorUI* editor) {
        m_editorUI = editor;

        if (!Popup::init(352.f, 252.f)) {
            return false;
        }

        this->setTitle("BPM Trigger");

        auto size = this->getContentSize();

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(menu);

        m_profileLabel = CCLabelBMFont::create("Profile A", "goldFont.fnt");
        m_profileLabel->setScale(0.42f);
        m_profileLabel->setPosition({ size.width / 2.f, size.height - 58.f });
        m_mainLayer->addChild(m_profileLabel);

        auto prevTab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("<"),
            this,
            menu_selector(BPMPopup::onPrevTab)
        );
        prevTab->setPosition({ 40.f, size.height - 58.f });
        menu->addChild(prevTab);

        auto nextTab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">"),
            this,
            menu_selector(BPMPopup::onNextTab)
        );
        nextTab->setPosition({ size.width - 40.f, size.height - 58.f });
        menu->addChild(nextTab);

        auto makeLabel = [&](char const* text, float x, float y) {
            auto lbl = CCLabelBMFont::create(text, "goldFont.fnt");
            lbl->setScale(0.33f);
            lbl->setAnchorPoint({ 0.f, 0.5f });
            lbl->setPosition({ x, y });
            m_mainLayer->addChild(lbl);
            };

        auto makeInput = [&](float width, float x, float y) -> TextInput* {
            auto in = TextInput::create(width, "");
            in->setPosition({ x, y });
            m_mainLayer->addChild(in);
            return in;
            };

        float lx1 = 16.f;
        float rx1 = 100.f;
        float lx2 = 194.f;
        float rx2 = 278.f;

        makeLabel("BPM", lx1, 176.f);
        m_bpmInput = makeInput(72.f, rx1, 176.f);

        makeLabel("Count", lx1, 150.f);
        m_countInput = makeInput(72.f, rx1, 150.f);

        makeLabel("Start X", lx1, 124.f);
        m_startXInput = makeInput(72.f, rx1, 124.f);

        makeLabel("Step", lx1, 98.f);
        m_stepInput = makeInput(72.f, rx1, 98.f);

        makeLabel("Fade", lx1, 72.f);
        m_fadeInput = makeInput(72.f, rx1, 72.f);

        makeLabel("Hold", lx1, 46.f);
        m_holdInput = makeInput(72.f, rx1, 46.f);

        makeLabel("R", lx2, 176.f);
        m_rInput = makeInput(40.f, rx2, 176.f);

        makeLabel("G", lx2, 150.f);
        m_gInput = makeInput(40.f, rx2, 150.f);

        makeLabel("B", lx2, 124.f);
        m_bInput = makeInput(40.f, rx2, 124.f);

        makeLabel("Color", lx2, 98.f);
        m_colorPreview = cocos2d::CCLayerColor::create({ 255, 255, 255, 255 }, 44.f, 16.f);
        m_colorPreview->setPosition({ rx2 - 22.f, 90.f });
        m_mainLayer->addChild(m_colorPreview);

        makeLabel("Div", lx2, 70.f);
        m_dividerLabel = CCLabelBMFont::create("1/2", "bigFont.fnt");
        m_dividerLabel->setScale(0.30f);
        m_dividerLabel->setPosition({ 286.f, 70.f });
        m_mainLayer->addChild(m_dividerLabel);

        auto divLeft = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("<"),
            this,
            menu_selector(BPMPopup::onDividerLeft)
        );
        divLeft->setPosition({ 254.f, 70.f });
        menu->addChild(divLeft);

        auto divRight = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">"),
            this,
            menu_selector(BPMPopup::onDividerRight)
        );
        divRight->setPosition({ 318.f, 70.f });
        menu->addChild(divRight);

        makeLabel("Target", lx2, 44.f);
        m_targetLabel = CCLabelBMFont::create("BG", "bigFont.fnt");
        m_targetLabel->setScale(0.30f);
        m_targetLabel->setPosition({ 286.f, 44.f });
        m_mainLayer->addChild(m_targetLabel);

        auto targetLeft = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("<"),
            this,
            menu_selector(BPMPopup::onTargetLeft)
        );
        targetLeft->setPosition({ 250.f, 44.f });
        menu->addChild(targetLeft);

        auto targetRight = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">"),
            this,
            menu_selector(BPMPopup::onTargetRight)
        );
        targetRight->setPosition({ 322.f, 44.f });
        menu->addChild(targetRight);

        auto applyCurrent = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Apply"),
            this,
            menu_selector(BPMPopup::onApplyCurrent)
        );
        applyCurrent->setPosition({ 82.f, 18.f });
        menu->addChild(applyCurrent);

        auto applyBoth = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Both"),
            this,
            menu_selector(BPMPopup::onApplyBoth)
        );
        applyBoth->setPosition({ 176.f, 18.f });
        menu->addChild(applyBoth);

        auto closeBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Close"),
            this,
            menu_selector(BPMPopup::onCloseClicked)
        );
        closeBtn->setPosition({ 270.f, 18.f });
        menu->addChild(closeBtn);

        m_infoLabel = CCLabelBMFont::create("Ready", "goldFont.fnt");
        m_infoLabel->setScale(0.26f);
        m_infoLabel->setPosition({ size.width / 2.f, 210.f });
        m_mainLayer->addChild(m_infoLabel);

        loadCurrentProfileToUI();
        this->schedule(schedule_selector(BPMPopup::tickPreview), 0.05f);

        return true;
    }

    void tickPreview(float) {
        refreshPreview();
    }

    TriggerProfile& currentProfile() {
        return m_currentTab == 0 ? m_a : m_b;
    }

    void refreshPreview() {
        int r = 255, g = 255, b = 255;
        tryParseInt(m_rInput->getString(), r);
        tryParseInt(m_gInput->getString(), g);
        tryParseInt(m_bInput->getString(), b);

        r = std::clamp(r, 0, 255);
        g = std::clamp(g, 0, 255);
        b = std::clamp(b, 0, 255);

        if (m_colorPreview) {
            m_colorPreview->setColor({ (GLubyte)r, (GLubyte)g, (GLubyte)b });
        }
    }

    void loadCurrentProfileToUI() {
        auto& p = currentProfile();

        m_profileLabel->setString(m_currentTab == 0 ? "Profile A" : "Profile B");
        m_bpmInput->setString(fmt::format("{}", p.bpm));
        m_countInput->setString(fmt::format("{}", p.count));
        m_startXInput->setString(fmt::format("{}", p.startX));
        m_stepInput->setString(fmt::format("{}", p.stepMult));
        m_fadeInput->setString(fmt::format("{:.2f}", p.fade));
        m_holdInput->setString(fmt::format("{:.2f}", p.hold));

        m_rInput->setString(fmt::format("{}", p.r));
        m_gInput->setString(fmt::format("{}", p.g));
        m_bInput->setString(fmt::format("{}", p.b));

        m_dividerLabel->setString(dividerIndexToName(p.dividerIndex));
        m_targetLabel->setString(targetIndexToName(p.targetIndex));

        refreshPreview();
    }

    bool saveUIToCurrentProfile() {
        auto& p = currentProfile();
        float f = 0.f;
        int i = 0;

        if (!tryParseFloat(m_bpmInput->getString(), f) || f <= 0.f) return false;
        p.bpm = f;

        if (!tryParseInt(m_countInput->getString(), i) || i <= 0) return false;
        p.count = i;

        if (!tryParseFloat(m_startXInput->getString(), f)) return false;
        p.startX = f;

        if (!tryParseFloat(m_stepInput->getString(), f) || f <= 0.f) return false;
        p.stepMult = f;

        if (!tryParseFloat(m_fadeInput->getString(), f) || f < 0.f) return false;
        p.fade = f;

        if (!tryParseFloat(m_holdInput->getString(), f) || f < 0.f) return false;
        p.hold = f;

        if (!tryParseInt(m_rInput->getString(), i) || i < 0 || i > 255) return false;
        p.r = i;

        if (!tryParseInt(m_gInput->getString(), i) || i < 0 || i > 255) return false;
        p.g = i;

        if (!tryParseInt(m_bInput->getString(), i) || i < 0 || i > 255) return false;
        p.b = i;

        return true;
    }

    void trySelectCreated(gd::vector<GameObject*> const& objects) {
        if (!m_editorUI) return;

        // best-effort selection path
        for (auto* obj : objects) {
            if (!obj) continue;
            try {
                m_editorUI->selectObject(obj, false);
            }
            catch (...) {}
        }

        try {
            m_editorUI->updateButtons();
        }
        catch (...) {}
    }

    bool applyProfile(TriggerProfile const& p, float y, char const* name) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) {
            return false;
        }

        float secondsPerBeat = 60.f / p.bpm;
        float secondsStep = secondsPerBeat * dividerIndexToValue(p.dividerIndex);
        float stepX = secondsStep * p.stepMult;

        int pulseTriggerID = 1006;
        int targetID = targetIndexToColorID(p.targetIndex);

        gd::vector<GameObject*> createdObjects;
        int created = 0;

        for (int n = 0; n < p.count; n++) {
            float x = p.startX + stepX * static_cast<float>(n);

            auto obj = m_editorUI->m_editorLayer->createObject(pulseTriggerID, { x, y }, false);
            if (!obj) continue;

            if (auto effect = typeinfo_cast<EffectGameObject*>(obj)) {
                effect->m_triggerTargetColor = { (GLubyte)p.r, (GLubyte)p.g, (GLubyte)p.b };
                effect->m_duration = p.fade + p.hold;
                effect->m_fadeInDuration = p.fade;
                effect->m_holdDuration = p.hold;
                effect->m_fadeOutDuration = 0.f;

                effect->m_pulseMode = 0;
                effect->m_pulseTargetType = 0;
                effect->m_copyColorID = 0;
                effect->m_targetGroupID = 0;
                effect->setTargetID(targetID);
            }

            createdObjects.push_back(obj);
            created++;
        }

        trySelectCreated(createdObjects);

        m_infoLabel->setString(
            fmt::format("{}: {} trig | {} | F {:.2f} H {:.2f}", name, created, targetIndexToName(p.targetIndex), p.fade, p.hold).c_str()
        );
        return true;
    }

    void onPrevTab(CCObject*) {
        if (!saveUIToCurrentProfile()) {
            FLAlertLayer::create("Ошибка", "Проверь числа", "OK")->show();
            return;
        }
        m_currentTab = (m_currentTab + 1) % 2;
        loadCurrentProfileToUI();
    }

    void onNextTab(CCObject*) {
        if (!saveUIToCurrentProfile()) {
            FLAlertLayer::create("Ошибка", "Проверь числа", "OK")->show();
            return;
        }
        m_currentTab = (m_currentTab + 1) % 2;
        loadCurrentProfileToUI();
    }

    void onDividerLeft(CCObject*) {
        auto& p = currentProfile();
        p.dividerIndex = (p.dividerIndex + 3) % 4;
        m_dividerLabel->setString(dividerIndexToName(p.dividerIndex));
    }

    void onDividerRight(CCObject*) {
        auto& p = currentProfile();
        p.dividerIndex = (p.dividerIndex + 1) % 4;
        m_dividerLabel->setString(dividerIndexToName(p.dividerIndex));
    }

    void onTargetLeft(CCObject*) {
        auto& p = currentProfile();
        p.targetIndex = (p.targetIndex + 5) % 6;
        m_targetLabel->setString(targetIndexToName(p.targetIndex));
    }

    void onTargetRight(CCObject*) {
        auto& p = currentProfile();
        p.targetIndex = (p.targetIndex + 1) % 6;
        m_targetLabel->setString(targetIndexToName(p.targetIndex));
    }

    void onApplyCurrent(CCObject*) {
        if (!saveUIToCurrentProfile()) {
            FLAlertLayer::create("Ошибка", "Проверь числа", "OK")->show();
            return;
        }

        // выше от пола
        if (m_currentTab == 0) {
            applyProfile(m_a, 240.f, "A");
        }
        else {
            applyProfile(m_b, 285.f, "B");
        }
    }

    void onApplyBoth(CCObject*) {
        if (!saveUIToCurrentProfile()) {
            FLAlertLayer::create("Ошибка", "Проверь числа", "OK")->show();
            return;
        }

        // выше от пола
        applyProfile(m_a, 240.f, "A");
        applyProfile(m_b, 285.f, "B");
    }

    void onCloseClicked(CCObject*) {
        this->onClose(nullptr);
    }

public:
    static BPMPopup* create(EditorUI* editor) {
        auto ret = new BPMPopup();
        if (ret && ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer * editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu, 9999);

        auto spr = ButtonSprite::create("B");
        spr->setScale(0.52f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyEditorUI::onOpenPopup)
        );

        btn->setPosition({ 30.f, 30.f });
        menu->addChild(btn);

        return true;
    }

    void onOpenPopup(CCObject*) {
        BPMPopup::create(this)->show();
    }
};