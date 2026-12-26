#pragma once

#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <unordered_set>

namespace maestro {

    enum class MoveGrade {
        Brilliant,   // !!  Clean beat-synced transition & clear sightline
        Great,       // !   Strong rhythm & fair jump spacing
        Good,        //     Readable standard gameplay
        Inaccuracy,  // ?!  Tight sightline or off-beat input
        Mistake,     // ?   Blind portal transition or awkward hitbox cluster
        Blunder      // ??  Pre-crash error: broken trigger group, softlock, or impossible spike wall
    };

    struct DiagnosticItem {
        MoveGrade grade;
        float xPos = 0.f;
        float yPos = 0.f;
        int objectID = 0;
        std::string title;
        std::string explanation;
        bool autoFixable = false;
    };

    struct LevelReport {
        int brilliantCount = 0;
        int greatCount = 0;
        int goodCount = 0;
        int inaccuracyCount = 0;
        int mistakeCount = 0;
        int blunderCount = 0;
        float accuracyScore = 100.0f; // 0 to 100 Chess.com-style CAPS rating
        std::vector<DiagnosticItem> items;
    };

    class LevelAnalyzer {
    public:
        static LevelReport analyze(LevelEditorLayer* editor);
        static int autoFixIssues(LevelEditorLayer* editor, EditorUI* ui);
        static std::string gradeBadge(MoveGrade grade);
        static cocos2d::ccColor3B gradeColor(MoveGrade grade);
    };

} // namespace maestro
