#include "MaestroPopup.hpp"
#include "SafeGuard.hpp"
#if GEODE_COMP_GD_VERSION >= 22090
#include <Geode/utils/async.hpp>
#endif

using namespace geode::prelude;

namespace maestro {

#if GEODE_COMP_GD_VERSION >= 22090
    bool MaestroPopup::init(LevelEditorLayer* editor, EditorUI* ui) {
        if (!Popup::init(440.f, 290.f)) return false;
        m_editor = editor;
        m_ui = ui;
        this->buildContents();
        return true;
    }
#else
    bool MaestroPopup::setup() {
        this->buildContents();
        return true;
    }
#endif

    void MaestroPopup::buildContents() {
        this->setTitle("Editor Maestro  -  Humanlike Creator Assistant");

        auto winSize = m_mainLayer->getContentSize();

        m_reportArea = MDTextArea::create("Scanning level...", { 400.f, 125.f });
        m_reportArea->setPosition({ winSize.width / 2.f, winSize.height - 102.f });
        m_mainLayer->addChild(m_reportArea);

        m_songIdInput = TextInput::create(115.f, "Song ID");
        m_songIdInput->setFilter("0123456789");
        m_songIdInput->setPosition({ 82.f, 95.f });
        m_mainLayer->addChild(m_songIdInput);

        m_bpmInput = TextInput::create(95.f, "BPM (128)");
        m_bpmInput->setFilter("0123456789.");
        m_bpmInput->setString("128");
        m_bpmInput->setPosition({ 195.f, 95.f });
        m_mainLayer->addChild(m_bpmInput);

        auto* menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(menu);

        auto* setSongSpr = ButtonSprite::create("Set Song", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto* setSongBtn = CCMenuItemSpriteExtra::create(setSongSpr, this, menu_selector(MaestroPopup::onApplySong));
        setSongBtn->setPosition({ 292.f, 95.f });
        menu->addChild(setSongBtn);

        auto* mp3Spr = ButtonSprite::create("Load MP3/NONG", "goldFont.fnt", "GJ_button_05.png", 0.65f);
        auto* mp3Btn = CCMenuItemSpriteExtra::create(mp3Spr, this, menu_selector(MaestroPopup::onPickLocalMp3));
        mp3Btn->setPosition({ 378.f, 95.f });
        menu->addChild(mp3Btn);

        auto* fixSpr = ButtonSprite::create("Fix All Issues", "goldFont.fnt", "GJ_button_01.png", 0.72f);
        auto* fixBtn = CCMenuItemSpriteExtra::create(fixSpr, this, menu_selector(MaestroPopup::onAutoFix));
        fixBtn->setPosition({ 75.f, 42.f });
        menu->addChild(fixBtn);

        auto* syncSpr = ButtonSprite::create("Beat-Sync Layout", "goldFont.fnt", "GJ_button_02.png", 0.72f);
        auto* syncBtn = CCMenuItemSpriteExtra::create(syncSpr, this, menu_selector(MaestroPopup::onGenerateSyncedLayout));
        syncBtn->setPosition({ 198.f, 42.f });
        menu->addChild(syncBtn);

        auto* decoSpr = ButtonSprite::create("Auto-Decorate", "goldFont.fnt", "GJ_button_03.png", 0.72f);
        auto* decoBtn = CCMenuItemSpriteExtra::create(decoSpr, this, menu_selector(MaestroPopup::onDecorateLevel));
        decoBtn->setPosition({ 312.f, 42.f });
        menu->addChild(decoBtn);

        auto* styleSpr = ButtonSprite::create("Style", "bigFont.fnt", "GJ_button_04.png", 0.68f);
        auto* styleBtn = CCMenuItemSpriteExtra::create(styleSpr, this, menu_selector(MaestroPopup::onCycleStyle));
        styleBtn->setPosition({ 398.f, 42.f });
        menu->addChild(styleBtn);

        refreshReport();
    }

    void MaestroPopup::refreshReport() {
        auto report = LevelAnalyzer::analyze(m_editor);

        std::string md = fmt::format(
            "### Level Quality Rating: {:.1f}%  (0% AI - 100% Human Craft)\n"
            "- **Brilliant [!!]:** {}  |  **Great [!]:** {}  |  **Good [+]:** {}\n"
            "- **Inaccuracy [?!]:** {}  |  **Mistake [?]:** {}  |  **Blunder [??]:** {}\n\n",
            report.accuracyScore,
            report.brilliantCount, report.greatCount, report.goodCount,
            report.inaccuracyCount, report.mistakeCount, report.blunderCount
        );

        if (report.items.empty()) {
            md += "Your canvas is clean and ready! Use **Beat-Sync Layout** or place blocks to get live feedback.";
        } else {
            size_t limit = std::min<size_t>(4, report.items.size());
            for (size_t i = 0; i < limit; ++i) {
                const auto& item = report.items[i];
                md += fmt::format("- **{}** ({}): {}\n",
                    LevelAnalyzer::gradeBadge(item.grade),
                    item.title,
                    item.explanation
                );
            }
        }

        m_reportArea->setString(md);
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
        if (auto res = numFromString<float>(m_bpmInput->getString()); res.isOk()) {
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
        if (auto res = numFromString<int>(m_songIdInput->getString()); res.isOk()) {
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
        if (auto res = numFromString<int>(m_songIdInput->getString()); res.isOk() && res.unwrap() > 0) {
            songID = res.unwrap();
        }

        file::FilePickOptions options;
        options.filters.push_back({ "Audio Files (MP3/OGG/WAV)", { "*.mp3", "*.ogg", "*.wav" } });

#if GEODE_COMP_GD_VERSION >= 22090
        async::spawn(
            file::pick(file::PickMode::OpenFile, options),
            [editor = m_editor, songID](auto result) {
                if (result.isOk()) {
                    if (auto optPath = result.unwrap(); optPath.has_value()) {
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
#else
        m_pickListener.bind([editor = m_editor, songID](Task<Result<std::optional<std::filesystem::path>>>::Event* event) {
            if (auto* result = event->getValue(); result && result->isOk()) {
                if (auto optPath = result->unwrap(); optPath.has_value()) {
                    auto pathStr = optPath->string();
                    if (SongSyncEngine::setCustomSongForLevel(editor, songID, pathStr)) {
                        Notification::create(
                            fmt::format("Loaded NONG audio into Song ID {}!", songID),
                            NotificationIcon::Success
                        )->show();
                    }
                }
            }
        });
        m_pickListener.setFilter(file::pick(file::PickMode::OpenFile, options));
#endif
    }

    MaestroPopup* MaestroPopup::create(LevelEditorLayer* editor, EditorUI* ui) {
        auto* ret = new MaestroPopup();
#if GEODE_COMP_GD_VERSION >= 22090
        if (ret && ret->init(editor, ui)) {
#else
        ret->m_editor = editor;
        ret->m_ui = ui;
        if (ret && ret->initAnchored(440.f, 290.f)) {
#endif
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

} // namespace maestro
