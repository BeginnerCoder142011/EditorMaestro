#include "MaestroPopup.hpp"
#include "SafeGuard.hpp"
#include <filesystem>

using namespace geode::prelude;

namespace maestro {

    bool MaestroPopup::init(LevelEditorLayer* editor, EditorUI* ui) {
        if (!FLAlertLayer::init(150)) return false;

        m_editor = editor;
        m_ui = ui;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto center = ccp(winSize.width / 2.f, winSize.height / 2.f);

        auto* bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 450.f, 290.f });
        bg->setPosition(center);
        m_mainLayer->addChild(bg);

        auto* title = CCLabelBMFont::create("Editor Maestro  -  Humanlike Creator Assistant", "goldFont.fnt");
        title->setScale(0.66f);
        title->setPosition({ center.x, center.y + 122.f });
        m_mainLayer->addChild(title);

        auto* reportBox = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        reportBox->setColor({ 0, 0, 0 });
        reportBox->setOpacity(95);
        reportBox->setContentSize({ 415.f, 128.f });
        reportBox->setPosition({ center.x, center.y + 42.f });
        m_mainLayer->addChild(reportBox);

        m_reportLabel = CCLabelBMFont::create("Scanning level...", "chatFont.fnt");
        m_reportLabel->setScale(0.68f);
        m_reportLabel->setAlignment(kCCTextAlignmentLeft);
        m_reportLabel->setPosition({ center.x, center.y + 42.f });
        m_mainLayer->addChild(m_reportLabel);

        // Song ID & BPM Inputs
        auto* songBg = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        songBg->setColor({ 0, 0, 0 });
        songBg->setOpacity(110);
        songBg->setContentSize({ 110.f, 28.f });
        songBg->setPosition({ center.x - 148.f, center.y - 48.f });
        m_mainLayer->addChild(songBg);

        m_songIdInput = CCTextInputNode::create(100.f, 24.f, "Song ID", "bigFont.fnt");
        m_songIdInput->setAllowedChars("0123456789");
        m_songIdInput->setLabelPlaceholderScale(0.45f);
        m_songIdInput->setMaxLabelScale(0.55f);
        m_songIdInput->setPosition({ center.x - 148.f, center.y - 48.f });
        m_mainLayer->addChild(m_songIdInput);

        auto* bpmBg = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        bpmBg->setColor({ 0, 0, 0 });
        bpmBg->setOpacity(110);
        bpmBg->setContentSize({ 90.f, 28.f });
        bpmBg->setPosition({ center.x - 38.f, center.y - 48.f });
        m_mainLayer->addChild(bpmBg);

        m_bpmInput = CCTextInputNode::create(80.f, 24.f, "BPM", "bigFont.fnt");
        m_bpmInput->setAllowedChars("0123456789.");
        m_bpmInput->setString("128");
        m_bpmInput->setLabelPlaceholderScale(0.45f);
        m_bpmInput->setMaxLabelScale(0.55f);
        m_bpmInput->setPosition({ center.x - 38.f, center.y - 48.f });
        m_mainLayer->addChild(m_bpmInput);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(m_buttonMenu);

        auto* closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.8f);
        auto* closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(MaestroPopup::onCloseBtn));
        closeBtn->setPosition({ center.x - 216.f, center.y + 136.f });
        m_buttonMenu->addChild(closeBtn);

        auto* setSongSpr = ButtonSprite::create("Set Song", "goldFont.fnt", "GJ_button_01.png", 0.62f);
        auto* setSongBtn = CCMenuItemSpriteExtra::create(setSongSpr, this, menu_selector(MaestroPopup::onApplySong));
        setSongBtn->setPosition({ center.x + 56.f, center.y - 48.f });
        m_buttonMenu->addChild(setSongBtn);

        auto* mp3Spr = ButtonSprite::create("Load MP3/NONG", "goldFont.fnt", "GJ_button_05.png", 0.62f);
        auto* mp3Btn = CCMenuItemSpriteExtra::create(mp3Spr, this, menu_selector(MaestroPopup::onPickLocalMp3));
        mp3Btn->setPosition({ center.x + 156.f, center.y - 48.f });
        m_buttonMenu->addChild(mp3Btn);

        auto* fixSpr = ButtonSprite::create("Fix All Issues", "goldFont.fnt", "GJ_button_01.png", 0.68f);
        auto* fixBtn = CCMenuItemSpriteExtra::create(fixSpr, this, menu_selector(MaestroPopup::onAutoFix));
        fixBtn->setPosition({ center.x - 150.f, center.y - 102.f });
        m_buttonMenu->addChild(fixBtn);

        auto* syncSpr = ButtonSprite::create("Beat-Sync Layout", "goldFont.fnt", "GJ_button_02.png", 0.68f);
        auto* syncBtn = CCMenuItemSpriteExtra::create(syncSpr, this, menu_selector(MaestroPopup::onGenerateSyncedLayout));
        syncBtn->setPosition({ center.x - 26.f, center.y - 102.f });
        m_buttonMenu->addChild(syncBtn);

        auto* decoSpr = ButtonSprite::create("Auto-Decorate", "goldFont.fnt", "GJ_button_03.png", 0.68f);
        auto* decoBtn = CCMenuItemSpriteExtra::create(decoSpr, this, menu_selector(MaestroPopup::onDecorateLevel));
        decoBtn->setPosition({ center.x + 92.f, center.y - 102.f });
        m_buttonMenu->addChild(decoBtn);

        auto* styleSpr = ButtonSprite::create("Style", "bigFont.fnt", "GJ_button_04.png", 0.64f);
        auto* styleBtn = CCMenuItemSpriteExtra::create(styleSpr, this, menu_selector(MaestroPopup::onCycleStyle));
        styleBtn->setPosition({ center.x + 182.f, center.y - 102.f });
        m_buttonMenu->addChild(styleBtn);

        refreshReport();
        return true;
    }

    void MaestroPopup::refreshReport() {
        auto report = LevelAnalyzer::analyze(m_editor);

        std::string text = fmt::format(
            "Level Quality Rating: {:.1f}%  (0% AI - 100% Human Craft)\n"
            "Brilliant [!!]: {}  |  Great [!]: {}  |  Good [+]: {}\n"
            "Inaccuracy [?!]: {}  |  Mistake [?]: {}  |  Blunder [??]: {}\n",
            report.accuracyScore,
            report.brilliantCount, report.greatCount, report.goodCount,
            report.inaccuracyCount, report.mistakeCount, report.blunderCount
        );

        if (report.items.empty()) {
            text += "Canvas is clean! Use Beat-Sync Layout or place blocks for live grading.";
        } else {
            size_t limit = std::min<size_t>(3, report.items.size());
            for (size_t i = 0; i < limit; ++i) {
                const auto& item = report.items[i];
                text += fmt::format("\n{} ({}): {}",
                    LevelAnalyzer::gradeBadge(item.grade),
                    item.title,
                    item.explanation
                );
            }
        }

        m_reportLabel->setString(text.c_str());
    }

    void MaestroPopup::onAutoFix(CCObject*) {
        int fixed = LevelAnalyzer::autoFixIssues(m_editor, m_ui);
        Notification::create(
            fmt::format("Maestro fixed {} gameplay & trigger issues!", fixed),
            NotificationIcon::Success
        )->show();
        refreshReport();
    }

    void MaestroPopup::onGenerateSyncedLayout(CCObject*) {
        float bpm = 128.0f;
        std::string bpmStr = m_bpmInput->getString();
        if (auto res = numFromString<float>(bpmStr); res.isOk()) {
            bpm = res.unwrap();
        }
        bool humanize = Mod::get()->getSettingValue<bool>("humanize-jitter");
        auto beats = SongSyncEngine::analyzeSongBeats(m_editor, bpm, 45.0f);
        int placed = SongSyncEngine::buildSyncedLayout(m_editor, m_ui, beats, humanize);

        Notification::create(
            fmt::format("Built {} beat-synced objects at {:.0f} BPM!", placed, bpm),
            NotificationIcon::Success
        )->show();
        refreshReport();
    }

    void MaestroPopup::onDecorateLevel(CCObject*) {
        int added = SongSyncEngine::decorateCurrentLevel(m_editor, m_ui, m_selectedStyle);
        Notification::create(
            fmt::format("Added {} layered deco details!", added),
            NotificationIcon::Success
        )->show();
        refreshReport();
    }

    void MaestroPopup::onCycleStyle(CCObject*) {
        int next = (static_cast<int>(m_selectedStyle) + 1) % 4;
        m_selectedStyle = static_cast<DecoStyle>(next);
        const char* names[] = { "Modern Clean", "Neon Tech", "Sunset Glow", "Retro Classic" };
        Notification::create(fmt::format("Deco Theme: {}", names[next]), NotificationIcon::Info)->show();
    }

    void MaestroPopup::onApplySong(CCObject*) {
        int songID = 0;
        std::string idStr = m_songIdInput->getString();
        if (auto res = numFromString<int>(idStr); res.isOk()) {
            songID = res.unwrap();
        }
        if (songID > 0 && SongSyncEngine::setCustomSongForLevel(m_editor, songID)) {
            Notification::create(fmt::format("Active Song ID set to {}", songID), NotificationIcon::Success)->show();
        } else {
            Notification::create("Enter a valid numeric Song ID first.", NotificationIcon::Warning)->show();
        }
    }

    void MaestroPopup::onPickLocalMp3(CCObject*) {
        int songID = 1000001;
        std::string idStr = m_songIdInput->getString();
        if (auto res = numFromString<int>(idStr); res.isOk() && res.unwrap() > 0) {
            songID = res.unwrap();
        }

        file::FilePickOptions options;
        options.filters.push_back({ "Audio Files (MP3/OGG/WAV)", { "*.mp3", "*.ogg", "*.wav" } });

#if GEODE_COMP_GD_VERSION >= 22090
        geode::async::spawn(
            file::pick(file::PickMode::OpenFile, options),
            [editor = m_editor, songID](auto result) {
                if (result.isOk()) {
                    if (auto optPath = std::move(result).unwrap(); optPath.has_value()) {
                        std::filesystem::path fsPath(optPath->native());
                        auto u8 = fsPath.u8string();
                        std::string pathStr(reinterpret_cast<const char*>(u8.data()), u8.size());
                        if (SongSyncEngine::setCustomSongForLevel(editor, songID, pathStr)) {
                            Notification::create(
                                fmt::format("Loaded NONG audio into Song ID {}!", songID),
                                NotificationIcon::Success
                            )->show();
                        }
                    }
                }
            }
        );
#else
        geode::async::spawn(
            file::pick(file::PickMode::OpenFile, options),
            [editor = m_editor, songID](auto result) {
                if (result.isOk()) {
                    if (auto optPath = std::move(result).unwrap(); optPath.has_value()) {
                        auto pathStr = geode::utils::string::pathToString(*optPath);
                        if (SongSyncEngine::setCustomSongForLevel(editor, songID, pathStr)) {
                            Notification::create(
                                fmt::format("Loaded NONG audio into Song ID {}!", songID),
                                NotificationIcon::Success
                            )->show();
                        }
                    }
                }
            }
        );
#endif
    }

    void MaestroPopup::onCloseBtn(CCObject*) {
        this->keyBackClicked();
    }

    void MaestroPopup::keyBackClicked() {
        this->removeFromParentAndCleanup(true);
    }

    MaestroPopup* MaestroPopup::create(LevelEditorLayer* editor, EditorUI* ui) {
        auto* ret = new MaestroPopup();
        if (ret && ret->init(editor, ui)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

} // namespace maestro
