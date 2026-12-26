#include "TutorialOverlay.hpp"

using namespace geode::prelude;

namespace maestro {

#if GEODE_COMP_GD_VERSION >= 22090
    bool TutorialOverlay::init() {
        if (!Popup::init(380.f, 240.f)) return false;
        this->buildContents();
        return true;
    }
#else
    bool TutorialOverlay::setup() {
        this->buildContents();
        return true;
    }
#endif

    void TutorialOverlay::buildContents() {
        this->setTitle("Welcome to Editor Maestro");

        m_steps = {
            {
                "STEP 1 / 4  -  100% HUMANLIKE CRAFT",
                "Zero AI Slop. Pure Creator Geometry.",
                "Editor Maestro uses deterministic sightline math, speed-portal physics, and layered block architecture—never generic AI noise."
            },
            {
                "STEP 2 / 4  -  CHESS.COM LEVEL REVIEW",
                "Grade Every Jump & Catch Crashes Early",
                "Inspect your level for **Brilliant [!!]**, **Great [!]**, **Mistake [?]**, and **Blunder [??]** placements—fixing broken triggers before playtesting."
            },
            {
                "STEP 3 / 4  -  SONG-SYNC & NONG / MP3",
                "Build & Decorate Straight on the Beat",
                "Analyze your active song or custom **NONG / MP3** file to generate synced gameplay, pulse triggers, and cohesive decoration."
            },
            {
                "STEP 4 / 4  -  CONTROLLER & BLUETOOTH",
                "Full Gamepad Navigation Ready",
                "Use your Bluetooth or wired controller D-Pad/Stick to snap objects, shoulder buttons to cycle tools, and **Y / Triangle** to open Maestro."
            }
        };

        auto winSize = m_mainLayer->getContentSize();

        m_badgeLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_badgeLabel->setScale(0.45f);
        m_badgeLabel->setPosition({ winSize.width / 2.f, winSize.height - 46.f });
        m_mainLayer->addChild(m_badgeLabel);

        m_titleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_titleLabel->setScale(0.55f);
        m_titleLabel->setPosition({ winSize.width / 2.f, winSize.height - 72.f });
        m_mainLayer->addChild(m_titleLabel);

        m_bodyArea = MDTextArea::create("", { 320.f, 95.f });
        m_bodyArea->setPosition({ winSize.width / 2.f, winSize.height / 2.f - 8.f });
        m_mainLayer->addChild(m_bodyArea);

        auto* btnMenu = CCMenu::create();
        btnMenu->setPosition({ winSize.width / 2.f, 28.f });
        m_mainLayer->addChild(btnMenu);

        auto* nextSpr = ButtonSprite::create("Next Step", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        m_nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(TutorialOverlay::onNextStep));
        m_nextBtn->setPosition({ 65.f, 0.f });
        btnMenu->addChild(m_nextBtn);

        auto* skipSpr = ButtonSprite::create("Skip", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        auto* skipBtn = CCMenuItemSpriteExtra::create(skipSpr, this, menu_selector(TutorialOverlay::onSkip));
        skipBtn->setPosition({ -75.f, 0.f });
        btnMenu->addChild(skipBtn);

        renderCurrentStep(true);
    }

    void TutorialOverlay::renderCurrentStep(bool animate) {
        if (m_currentIndex >= m_steps.size()) return;
        const auto& step = m_steps[m_currentIndex];

        m_badgeLabel->setString(step.badge.c_str());
        m_titleLabel->setString(step.title.c_str());
        m_bodyArea->setString(step.body);

        if (animate) {
            m_titleLabel->setScale(0.35f);
            m_titleLabel->runAction(CCEaseBackOut::create(CCScaleTo::create(0.28f, 0.55f)));

            m_bodyArea->setOpacity(0);
            m_bodyArea->runAction(CCFadeIn::create(0.25f));
        }

        if (m_currentIndex + 1 == m_steps.size()) {
            auto* finishSpr = ButtonSprite::create("Let's Build!", "goldFont.fnt", "GJ_button_01.png", 0.8f);
            m_nextBtn->setNormalImage(finishSpr);
        }
    }

    void TutorialOverlay::onNextStep(CCObject*) {
        if (m_currentIndex + 1 < m_steps.size()) {
            m_currentIndex++;
            renderCurrentStep(true);
        } else {
            Mod::get()->setSavedValue("tutorial-seen-v1", true);
            Mod::get()->setSettingValue("show-tutorial", false);
            this->onClose(nullptr);
        }
    }

    void TutorialOverlay::onSkip(CCObject*) {
        Mod::get()->setSavedValue("tutorial-seen-v1", true);
        Mod::get()->setSettingValue("show-tutorial", false);
        this->onClose(nullptr);
    }

    TutorialOverlay* TutorialOverlay::create() {
        auto* ret = new TutorialOverlay();
#if GEODE_COMP_GD_VERSION >= 22090
        if (ret && ret->init()) {
#else
        if (ret && ret->initAnchored(380.f, 240.f)) {
#endif
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void TutorialOverlay::showIfFirstTime(CCNode* parent) {
        bool seen = Mod::get()->getSavedValue<bool>("tutorial-seen-v1", false);
        bool forceReplay = Mod::get()->getSettingValue<bool>("show-tutorial");

        if (!seen || forceReplay) {
            if (auto* popup = TutorialOverlay::create()) {
                popup->show();
            }
        }
    }

} // namespace maestro
