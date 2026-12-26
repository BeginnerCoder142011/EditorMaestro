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

    class TutorialOverlay : public FLAlertLayer {
    protected:
        std::vector<TutorialStep> m_steps;
        size_t m_currentIndex = 0;
        cocos2d::CCLabelBMFont* m_badgeLabel = nullptr;
        cocos2d::CCLabelBMFont* m_titleLabel = nullptr;
        cocos2d::CCLabelBMFont* m_bodyLabel = nullptr;
        CCMenuItemSpriteExtra* m_nextBtn = nullptr;

        bool init() override;
        void keyBackClicked() override;
        void renderCurrentStep(bool animate);
        void onNextStep(cocos2d::CCObject*);
        void onSkip(cocos2d::CCObject*);

    public:
        static TutorialOverlay* create();
        static void showIfFirstTime(cocos2d::CCNode* parent);
    };

} // namespace maestro
