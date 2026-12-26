#pragma once

#include <Geode/Geode.hpp>
#include <vector>
#include <string>

namespace maestro {

    struct TutorialStep {
        std::string badge;
        std::string title;
        std::string body;
    };

    class TutorialOverlay : public geode::Popup {
    protected:
        std::vector<TutorialStep> m_steps;
        size_t m_currentIndex = 0;
        cocos2d::CCLabelBMFont* m_badgeLabel = nullptr;
        cocos2d::CCLabelBMFont* m_titleLabel = nullptr;
        geode::MDTextArea* m_bodyArea = nullptr;
        CCMenuItemSpriteExtra* m_nextBtn = nullptr;

        bool init();
        void renderCurrentStep(bool animate);
        void onNextStep(cocos2d::CCObject*);
        void onSkip(cocos2d::CCObject*);

    public:
        static TutorialOverlay* create();
        static void showIfFirstTime(cocos2d::CCNode* parent);
    };

} // namespace maestro
