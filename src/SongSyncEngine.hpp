#pragma once

#include <Geode/Geode.hpp>
#include <vector>
#include <string>

namespace maestro {

    enum class DecoStyle {
        ModernClean,
        NeonTech,
        SunsetGlow,
        RetroClassic
    };

    struct BeatMarker {
        float timeSeconds = 0.f;
        float xPosition = 0.f;
        float energy = 0.f; // 0.0 to 1.0 onset strength
        bool isDownbeat = false;
    };

    class SongSyncEngine {
    public:
        // Resolves custom NONG / MP3 / OGG path or official/Newgrounds song path
        static std::string resolveActiveSongPath(LevelEditorLayer* editor);

        // Sets song ID or custom NONG MP3 path on the current level safely
        static bool setCustomSongForLevel(LevelEditorLayer* editor, int songID, std::string_view customMp3Path = "");

        // Analyzes song audio energy via FMOD or BPM fallback to generate exact beat X-coordinates
        static std::vector<BeatMarker> analyzeSongBeats(LevelEditorLayer* editor, float fallbackBPM = 128.0f, float durationSeconds = 45.0f);

        // Builds a 100% deterministic, humanlike synced layout from analyzed beats
        static int buildSyncedLayout(LevelEditorLayer* editor, EditorUI* ui, const std::vector<BeatMarker>& beats, bool humanize);

        // Decorates existing bare blocks/layout with cohesive multi-layer human craftsmanship
        static int decorateCurrentLevel(LevelEditorLayer* editor, EditorUI* ui, DecoStyle style);
    };

} // namespace maestro
