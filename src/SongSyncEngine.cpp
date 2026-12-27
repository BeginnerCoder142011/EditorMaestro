#include "SongSyncEngine.hpp"
#include "SafeGuard.hpp"
#include <cmath>
#include <filesystem>
#include <random>

using namespace geode::prelude;

namespace maestro {

    namespace {
        // Standard GD 1x speed in units per second (~311.58 px/s -> ~10.386 blocks/s)
        constexpr float kSpeed1xUnitsPerSec = 311.58f;

        GameObject* createEditorObject(LevelEditorLayer* editor, int objectID, cocos2d::CCPoint pos) {
            if (!editor) return nullptr;
            auto* obj = editor->createObject(objectID, pos, false);
            return obj;
        }
    }

    std::string SongSyncEngine::resolveActiveSongPath(LevelEditorLayer* editor) {
        if (!isEditorSafe(editor)) return "";
        std::string resolved;

        runSafely("SongSyncEngine::resolveActiveSongPath", [&]() {
            auto* level = editor->m_level;
            if (!level) return;

            int customSongID = level->m_songID;
            if (customSongID > 0) {
                auto songPath = std::string(MusicDownloadManager::sharedState()->pathForSong(customSongID));
                if (!songPath.empty() && std::filesystem::exists(songPath)) {
                    resolved = songPath;
                    return;
                }
            }
        });

        return resolved;
    }

    bool SongSyncEngine::setCustomSongForLevel(LevelEditorLayer* editor, int songID, std::string_view customMp3Path) {
        if (!isEditorSafe(editor)) return false;

        return runSafely("SongSyncEngine::setCustomSongForLevel", [&]() {
            auto* level = editor->m_level;
            if (!level) return;

            if (songID > 0) {
                level->m_songID = songID;
                level->m_audioTrack = 0;
            }

            // If user picked a local MP3/OGG NONG file, copy it to the GD songs folder under songID
            if (!customMp3Path.empty() && songID > 0 && std::filesystem::exists(customMp3Path)) {
                auto targetPath = std::string(MusicDownloadManager::sharedState()->pathForSong(songID));
                if (!targetPath.empty()) {
                    std::error_code ec;
                    std::filesystem::copy_file(
                        customMp3Path,
                        targetPath,
                        std::filesystem::copy_options::overwrite_existing,
                        ec
                    );
                }
            }
        });
    }

    std::vector<BeatMarker> SongSyncEngine::analyzeSongBeats(LevelEditorLayer* editor, float fallbackBPM, float durationSeconds) {
        std::vector<BeatMarker> markers;
        if (!isEditorSafe(editor)) return markers;

        runSafely("SongSyncEngine::analyzeSongBeats", [&]() {
            float bpm = std::clamp(fallbackBPM, 60.0f, 240.0f);
            std::string songPath = resolveActiveSongPath(editor);

            // Check FMOD audio duration if local MP3/OGG song exists
            if (!songPath.empty()) {
                if (auto* fmodEngine = FMODAudioEngine::sharedEngine(); fmodEngine && fmodEngine->m_system) {
                    FMOD::Sound* sound = nullptr;
                    FMOD_RESULT res = fmodEngine->m_system->createSound(
                        songPath.c_str(),
                        FMOD_OPENONLY | FMOD_ACCURATETIME,
                        nullptr,
                        &sound
                    );
                    if (res == FMOD_OK && sound) {
                        unsigned int lengthMs = 0;
                        sound->getLength(&lengthMs, FMOD_TIMEUNIT_MS);
                        float totalSec = std::min(durationSeconds, static_cast<float>(lengthMs) / 1000.0f);
                        if (totalSec > 2.0f) {
                            durationSeconds = totalSec;
                        }
                        sound->release();
                    }
                }
            }

            float beatInterval = 60.0f / bpm;
            int beatIndex = 0;
            for (float t = 1.0f; t < durationSeconds; t += beatInterval, ++beatIndex) {
                bool downbeat = (beatIndex % 4 == 0);
                float energy = downbeat ? 0.95f : ((beatIndex % 2 == 0) ? 0.72f : 0.48f);
                float xPos = 300.0f + (t * kSpeed1xUnitsPerSec);
                markers.push_back({ t, xPos, energy, downbeat });
            }
        });

        return markers;
    }

    int SongSyncEngine::buildSyncedLayout(LevelEditorLayer* editor, EditorUI* ui, const std::vector<BeatMarker>& beats, bool humanize) {
        if (!isEditorSafe(editor) || beats.empty()) return 0;
        int placed = 0;

        runSafely("SongSyncEngine::buildSyncedLayout", [&]() {
            std::mt19937 rng(1337);
            std::uniform_real_distribution<float> jitterDist(-4.0f, 4.0f);

            float currentPlatformY = 15.0f;
            int stepCounter = 0;

            for (const auto& beat : beats) {
                float x = beat.xPosition + (humanize ? jitterDist(rng) : 0.0f);
                x = std::round(x / 15.0f) * 15.0f;

                if (beat.isDownbeat) {
                    createEditorObject(editor, 1, { x, currentPlatformY });
                    createEditorObject(editor, 1, { x + 30.f, currentPlatformY });
                    placed += 2;

                    if (stepCounter % 2 == 0) {
                        createEditorObject(editor, 36, { x + 15.f, currentPlatformY + 60.f });
                        placed++;
                    } else {
                        createEditorObject(editor, 1006, { x, currentPlatformY + 150.f });
                        placed++;
                    }
                    currentPlatformY = (currentPlatformY < 75.f) ? currentPlatformY + 30.f : 15.f;
                } else if (beat.energy > 0.65f) {
                    createEditorObject(editor, 1, { x - 30.f, currentPlatformY });
                    createEditorObject(editor, 8, { x, currentPlatformY + 30.f });
                    createEditorObject(editor, 1, { x + 30.f, currentPlatformY });
                    placed += 3;
                }
                stepCounter++;
            }

            if (ui) {
                ui->updateButtons();
            }
        });

        return placed;
    }

    int SongSyncEngine::decorateCurrentLevel(LevelEditorLayer* editor, EditorUI* ui, DecoStyle style) {
        if (!isEditorSafe(editor)) return 0;
        int decoAdded = 0;

        runSafely("SongSyncEngine::decorateCurrentLevel", [&]() {
            std::vector<GameObject*> baseBlocks;
            for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
                if (!obj) continue;
                if (obj->m_objectID >= 1 && obj->m_objectID <= 7) {
                    baseBlocks.push_back(obj);
                }
            }

            int trimObjectID = 211;
            int glowObjectID = 1888;
            if (style == DecoStyle::NeonTech) {
                trimObjectID = 503;
            } else if (style == DecoStyle::SunsetGlow) {
                trimObjectID = 914;
            } else if (style == DecoStyle::RetroClassic) {
                trimObjectID = 42;
            }

            for (auto* block : baseBlocks) {
                auto pos = block->getPosition();
                if (auto* trim = createEditorObject(editor, trimObjectID, pos)) {
                    trim->m_zLayer = ZLayer::T1;
                    decoAdded++;
                }
                if (auto* glow = createEditorObject(editor, glowObjectID, { pos.x, pos.y + 12.f })) {
                    glow->m_zLayer = ZLayer::B1;
                    decoAdded++;
                }
            }

            if (ui) {
                ui->updateButtons();
            }
        });

        return decoAdded;
    }

} // namespace maestro
