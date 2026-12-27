#pragma once

#include <Geode/Geode.hpp>
#include "LevelAnalyzer.hpp"
#include "SongSyncEngine.hpp"

namespace maestro {

    class MaestroPopup : public FLAlertLayer {
    protected:
        LevelEditorLayer* m_editor = nullptr;
        EditorUI* m_ui = nullptr;
        cocos2d::CCLabelBMFont* m_reportLabel = nullptr;
        CCTextInputNode* m_bpmInput = nullptr;
        CCTextInputNode* m_songIdInput = nullptr;
        DecoStyle m_selectedStyle = DecoStyle::ModernClean;

        bool init(LevelEditorLayer* editor, EditorUI* ui);
        void keyBackClicked() override;
        void refreshReport();

        void onCloseBtn(cocos2d::CCObject*);
        void onAutoFix(cocos2d::CCObject*);
        void onGenerateSyncedLayout(cocos2d::CCObject*);
        void onDecorateLevel(cocos2d::CCObject*);
        void onCycleStyle(cocos2d::CCObject*);
        void onApplySong(cocos2d::CCObject*);
        void onPickLocalMp3(cocos2d::CCObject*);

    public:
        static MaestroPopup* create(LevelEditorLayer* editor, EditorUI* ui);
    };

} // namespace maestro
