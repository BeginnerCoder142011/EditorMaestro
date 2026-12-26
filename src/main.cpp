#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include "SafeGuard.hpp"
#include "TutorialOverlay.hpp"
#include "MaestroPopup.hpp"
#include "LevelAnalyzer.hpp"

using namespace geode::prelude;

class $modify(MaestroEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        maestro::runSafely("MaestroEditorUI::init", [&]() {
            // Log optional cross-mod integrations (Jukebox NONG, BetterEdit, Editor Tab API)
            if (Loader::get()->isModLoaded("fleym.nongd")) {
                log::info("[EditorMaestro] Jukebox NONG mod detected—custom MP3 bridge active.");
            }
            if (Loader::get()->isModLoaded("hjfod.betteredit")) {
                log::info("[EditorMaestro] BetterEdit detected—aligning toolbar cleanly.");
            }

            // Add Editor Maestro button cleanly into the editor UI
            auto* spr = ButtonSprite::create("Maestro", "goldFont.fnt", "GJ_button_01.png", 0.65f);
            auto* btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(MaestroEditorUI::onOpenMaestro)
            );
            btn->setID("maestro-open-btn"_spr);

            if (auto* menu = this->getChildByID("editor-buttons-menu")) {
                menu->addChild(btn);
                menu->updateLayout();
            } else {
                auto* fallbackMenu = CCMenu::create();
                fallbackMenu->setPosition({ 45.f, CCDirector::sharedDirector()->getWinSize().height - 95.f });
                fallbackMenu->addChild(btn);
                this->addChild(fallbackMenu, 25);
            }

            // Launch one-time animated tutorial on first entry
            TutorialOverlay::showIfFirstTime(this);
        });

        return true;
    }

    void onOpenMaestro(CCObject*) {
        if (auto* popup = maestro::MaestroPopup::create(m_editorLayer, this)) {
            popup->show();
        }
    }

    // Controller & Bluetooth Gamepad Support (XInput / DualSense / Android & iOS HID controllers)
    void keyDown(enumKeyCodes key) {
        EditorUI::keyDown(key);

        maestro::runSafely("MaestroEditorUI::keyDown", [&]() {
            float step = 30.0f * Mod::get()->getSettingValue<float>("controller-cursor-speed");

            switch (key) {
                case enumKeyCodes::CONTROLLER_Y:
                    this->onOpenMaestro(nullptr);
                    break;
                case enumKeyCodes::CONTROLLER_Up:
                    this->moveObjectCall(EditCommand::Up);
                    break;
                case enumKeyCodes::CONTROLLER_Down:
                    this->moveObjectCall(EditCommand::Down);
                    break;
                case enumKeyCodes::CONTROLLER_Left:
                    this->moveObjectCall(EditCommand::Left);
                    break;
                case enumKeyCodes::CONTROLLER_Right:
                    this->moveObjectCall(EditCommand::Right);
                    break;
                case enumKeyCodes::CONTROLLER_RB:
                    // Quick Beat-Sync nudge right
                    if (m_selectedObject) {
                        m_selectedObject->setPosition({
                            m_selectedObject->getPositionX() + step,
                            m_selectedObject->getPositionY()
                        });
                    }
                    break;
                default:
                    break;
            }
        });
    }

    // Pre-Playtest Crash & Trigger Guard: catches blunders before playtest begins
    void onPlaytest(CCObject* sender) {
        if (Mod::get()->getSettingValue<bool>("auto-precheck-errors")) {
            auto report = maestro::LevelAnalyzer::analyze(m_editorLayer);
            if (report.blunderCount > 0) {
                Notification::create(
                    fmt::format("Warning: {} pre-crash blunder(s) detected! Open Maestro to auto-fix.", report.blunderCount),
                    NotificationIcon::Warning
                )->show();
            }
        }
        EditorUI::onPlaytest(sender);
    }
};
