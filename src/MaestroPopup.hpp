#pragma once

#include <Geode/Geode.hpp>
#include <optional>
#include <filesystem>
#include "LevelAnalyzer.hpp"
#include "SongSyncEngine.hpp"

namespace maestro {

#if GEODE_COMP_GD_VERSION >= 22090
    class MaestroPopup : public geode::Popup {
#else
    class MaestroPopup : public geode::Popup<> {
#endif
    protected:
        LevelEditorLayer* m_editor = nullptr;
        EditorUI* m_ui = nullptr;
        geode::MDTextArea* m_reportArea = nullptr;
        geode::TextInput* m_bpmInput = nullptr;
        geode::TextInput* m_songIdInput = nullptr;
        DecoStyle m_selectedStyle = DecoStyle::ModernClean;

#if GEODE_COMP_GD_VERSION < 22090
        geode::EventListener<geode::Task<geode::Result<std::optional<std::filesystem::path>>>> m_pickListener;
        bool setup() override;
#else
        bool init(LevelEditorLayer* editor, EditorUI* ui);
#endif
        void buildContents();
        void refreshReport();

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
