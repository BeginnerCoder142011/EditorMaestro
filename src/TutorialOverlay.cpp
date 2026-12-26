#include "TutorialOverlay.hpp"

using namespace geode::prelude;

namespace maestro {

    bool TutorialOverlay::init() {
        if (!FLAlertLayer::init(150)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto* bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 410.f, 235.f });
        bg->setPosition(winSize / 2.f);
        m_mainLayer->addChild(bg);

        auto* header = CCLabelBMFont::create("Welcome to Editor Maestro", "goldFont.fnt");
        header->setScale(0.72f);
        header->setPosition({ winSize.width / 2.f, winSize.height / 2.f + 92.f });
        m_mainLayer->addChild(header);

        m_steps = {
            {
                "STEP 1 / 4  -  100% HUMANLIKE CRAFT",
                "Zero AI Slop. Pure Creator Geometry.",
                "Uses deterministic sightline math, speed-portal physics,\nand layered block design instead of generic AI noise."
            },
            {
                "STEP 2 / 4  -  CHESS.COM LEVEL REVIEW",
                "Grade Every Jump & Catch Crashes Early",
                "Grades placements as Brilliant [!!], Great [!], Mistake [?],\nand Blunder [??]—fixing broken triggers before playtesting."
            },
            {
                "STEP 3 / 4  -  SONG-SYNC & NONG / MP3",
                "Build & Decorate Straight on the Beat",
                "Analyzes your active song or custom NONG / MP3 file to\ngenerate synced gameplay, pulse triggers, and decoration."
            },
            {
                "STEP 4 / 4  -  CONTROLLER & BLUETOOTH",
                "Full Gamepad Navigation Ready",
                "Use your Bluetooth or wired controller D-Pad to move objects,\nRB to nudge on-grid, and Y / Triangle to open Maestro."
            }
        };

        m_badgeLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_badgeLabel->setScale(0.46f);
        m_badgeLabel->setPosition({ winSize.width / 2.f, winSize.height / 2.f + 56.f });
        m_mainLayer->addChild(m_badgeLabel);

        m_titleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_titleLabel->setScale(0.54f);
        m_titleLabel->setPosition({ winSize.width / 2.f, winSize.height / 2.f + 30.f });
        m_mainLayer->addChild(m_titleLabel);

        m_bodyLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_bodyLabel->setScale(0.78f);
        m_bodyLabel->setAlignment(kCCTextAlignmentCenter);
        m_bodyLabel->setPosition({ winSize.width / 2.f, winSize.height / 2.f - 18.f });
        m_mainLayer->addChild(m_bodyLabel);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ winSize.width / 2.f, winSize.height / 2.f - 82.f });
        m_mainLayer->addChild(m_buttonMenu);

        auto* nextSpr = ButtonSprite::create("Next Step", "goldFont.fnt", "GJ_button_01.png", 0.78f);
        m_nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(TutorialOverlay::onNextStep));
        m_nextBtn->setPosition({ 68.f, 0.f });
        m_buttonMenu->addChild(m_nextBtn);

        auto* skipSpr = ButtonSprite::create("Skip", "bigFont.fnt", "GJ_button_04.png", 0.68f);
        auto* skipBtn = CCMenuItemSpriteExtra::create(skipSpr, this, menu_selector(TutorialOverlay::onSkip));
        skipBtn->setPosition({ -78.f, 0.f });
        m_buttonMenu->addChild(skipBtn);

        renderCurrentStep(true);
        return true;
    }

    void TutorialOverlay::renderCurrentStep(bool animate) {
        if (m_currentIndex >= m_steps.size()) return;
        const auto& step = m_steps[m_currentIndex];

        m_badgeLabel->setString(step.badge.c_str());
        m_titleLabel->setString(step.title.c_str());
        m_bodyLabel->setString(step.body.c_str());

        if (animate) {
            m_titleLabel->setScale(0.35f);
            m_titleLabel->runAction(CCEaseBackOut::create(CCScaleTo::create(0.28f, 0.54f)));
            m_bodyLabel->setOpacity(0);
            m_bodyLabel->runAction(CCFadeIn::create(0.25f));
        }

        if (m_currentIndex + 1 == m_steps.size()) {
            auto* finishSpr = ButtonSprite::create("Let's Build!", "goldFont.fnt", "GJ_button_01.png", 0.78f);
            m_nextBtn->setNormalImage(finishSpr);
        }
    }

    void TutorialOverlay::onNextStep(CCObject*) {
        if (m_currentIndex + 1 < m_steps.size()) {
            m_currentIndex++;
            renderCurrentStep(true);
        } else {
            this->keyBackClicked();
        }
    }

    void TutorialOverlay::onSkip(CCObject*) {
        this->keyBackClicked();
    }

    void TutorialOverlay::keyBackClicked() {
        Mod::get()->setSavedValue("tutorial-seen-v1", true);
        Mod::get()->setSettingValue("show-tutorial", false);
        this->removeFromParentAndCleanup(true);
    }

    TutorialOverlay* TutorialOverlay::create() {
        auto* ret = new TutorialOverlay();
        if (ret && ret->init()) {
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
