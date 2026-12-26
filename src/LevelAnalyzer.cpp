#include "LevelAnalyzer.hpp"
#include "SafeGuard.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace maestro {

    namespace {
        bool isHazardObject(int id) {
            // Core spikes, sawblades, and deadly floor/ceiling hazards
            static const std::unordered_set<int> kHazards = {
                8, 9, 39, 103, 135, 177, 178, 179, 180, 181, 182, 218, 421, 422, 1705, 1706, 1707
            };
            return kHazards.contains(id);
        }

        bool isPortalObject(int id) {
            static const std::unordered_set<int> kPortals = {
                10, 11, 12, 13, 45, 46, 47, 99, 101, 111, 200, 201, 202, 203, 286, 287, 660, 745, 1331, 1334, 1933
            };
            return kPortals.contains(id);
        }

        bool isOrbOrPad(int id) {
            static const std::unordered_set<int> kInteractives = {
                35, 36, 67, 84, 140, 141, 1022, 1330, 1332, 1333, 1704, 1751
            };
            return kInteractives.contains(id);
        }

        bool isTriggerObject(int id) {
            static const std::unordered_set<int> kTriggers = {
                29, 30, 104, 105, 744, 899, 900, 901, 915, 1006, 1007, 1049, 1268, 1346, 1347, 1520, 1585, 1595, 1616, 1811, 1814, 1815, 1817, 1912, 1913, 1914, 1916, 1917, 2015, 2016, 2062, 2903, 2905, 2907, 2909, 2910, 2911, 2912, 2913, 2914, 2915, 2916, 2917, 2919, 2920, 2921, 2922, 2923, 2924, 2999, 3006, 3007, 3008, 3016, 3022, 3027, 3029, 3030, 3031, 3602, 3603, 3604, 3605, 3606, 3607, 3608, 3609, 3612, 3613, 3614, 3615, 3617, 3618, 3619, 3620, 3640, 3641, 3642, 3643, 3655
            };
            return kTriggers.contains(id);
        }
    }

    std::string LevelAnalyzer::gradeBadge(MoveGrade grade) {
        switch (grade) {
            case MoveGrade::Brilliant:  return "[!!] Brilliant";
            case MoveGrade::Great:      return "[!] Great";
            case MoveGrade::Good:       return "[+] Good";
            case MoveGrade::Inaccuracy: return "[?!] Inaccuracy";
            case MoveGrade::Mistake:    return "[?] Mistake";
            case MoveGrade::Blunder:    return "[??] Blunder";
        }
        return "[+] Good";
    }

    ccColor3B LevelAnalyzer::gradeColor(MoveGrade grade) {
        switch (grade) {
            case MoveGrade::Brilliant:  return { 38, 194, 163 };  // Chess.com Teal
            case MoveGrade::Great:      return { 92, 156, 230 };  // Chess.com Blue
            case MoveGrade::Good:       return { 150, 188, 75 };  // Chess.com Green
            case MoveGrade::Inaccuracy: return { 240, 193, 92 };  // Chess.com Yellow
            case MoveGrade::Mistake:    return { 230, 145, 44 };  // Chess.com Orange
            case MoveGrade::Blunder:    return { 202, 52, 49 };   // Chess.com Red
        }
        return { 255, 255, 255 };
    }

    LevelReport LevelAnalyzer::analyze(LevelEditorLayer* editor) {
        LevelReport report;
        if (!isEditorSafe(editor)) {
            return report;
        }

        runSafely("LevelAnalyzer::analyze", [&]() {
            std::vector<GameObject*> objects;
            std::unordered_set<int> usedGroups;

            for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
                if (!obj) continue;
                objects.push_back(obj);
                if (obj->m_groups) {
                    for (int i = 0; i < obj->m_groupCount; ++i) {
                        if (obj->m_groups[i] > 0) {
                            usedGroups.insert(obj->m_groups[i]);
                        }
                    }
                }
            }

            std::sort(objects.begin(), objects.end(), [](GameObject* a, GameObject* b) {
                return a->getPositionX() < b->getPositionX();
            });

            // 1. Pre-crash & Trigger Integrity Checks
            for (auto* obj : objects) {
                int id = obj->m_objectID;
                float x = obj->getPositionX();
                float y = obj->getPositionY();

                if (y < -120.f || y > 2400.f) {
                    report.blunderCount++;
                    report.items.push_back({
                        MoveGrade::Blunder, x, y, id,
                        "Out-of-Bounds Object",
                        "Object sits outside safe camera/physics bounds and can cause visual or hitbox glitches.",
                        true
                    });
                }

                if (isTriggerObject(id)) {
                    if (auto* eff = typeinfo_cast<EffectGameObject*>(obj)) {
                        int targetGroup = eff->m_targetGroupID;
                        // Spawn trigger pointing to itself at 0 delay causes infinite recursion freeze
                        if (id == 1268 && targetGroup > 0 && eff->m_spawnDelay <= 0.001f && eff->m_groups) {
                            for (int i = 0; i < eff->m_groupCount; ++i) {
                                if (eff->m_groups[i] == targetGroup) {
                                    report.blunderCount++;
                                    report.items.push_back({
                                        MoveGrade::Blunder, x, y, id,
                                        "Infinite Spawn Trigger Loop",
                                        "Spawn trigger targets its own Group ID with 0s delay—would freeze GD on activation!",
                                        true
                                    });
                                }
                            }
                        } else if (targetGroup > 0 && !usedGroups.contains(targetGroup)) {
                            report.inaccuracyCount++;
                            report.items.push_back({
                                MoveGrade::Inaccuracy, x, y, id,
                                "Orphaned Trigger Target",
                                fmt::format("Trigger targets Group {}, which currently has 0 assigned objects.", targetGroup),
                                false
                            });
                        }
                    }
                }
            }

            // 2. Pairwise Sightline, Portal Transition & Rhythm Grading
            for (size_t i = 0; i < objects.size(); ++i) {
                auto* curr = objects[i];
                float cx = curr->getPositionX();
                float cy = curr->getPositionY();
                int cid = curr->m_objectID;

                if (i + 1 < objects.size()) {
                    auto* next = objects[i + 1];
                    float dx = next->getPositionX() - cx;
                    float dy = std::abs(next->getPositionY() - cy);
                    int nid = next->m_objectID;

                    // Portal immediately followed by spike without sightline buffer
                    if (isPortalObject(cid) && isHazardObject(nid) && dx < 95.f && dy < 45.f) {
                        report.mistakeCount++;
                        report.items.push_back({
                            MoveGrade::Mistake, next->getPositionX(), next->getPositionY(), nid,
                            "Blind Portal-to-Hazard",
                            "Hazard is placed under 3 grid spaces after a mode/gravity portal—unfair reaction time.",
                            true
                        });
                    }
                    // Overlapping duplicate hazards
                    else if (isHazardObject(cid) && isHazardObject(nid) && dx < 4.f && dy < 4.f) {
                        report.blunderCount++;
                        report.items.push_back({
                            MoveGrade::Blunder, next->getPositionX(), next->getPositionY(), nid,
                            "Stacked Duplicate Hazard",
                            "Overlapping identical hazards inflate object count and distort hitbox edges.",
                            true
                        });
                    }
                    // Well-spaced orb into hazard or synced transition
                    else if (isOrbOrPad(cid) && (isOrbOrPad(nid) || isPortalObject(nid)) && dx >= 120.f && dx <= 270.f) {
                        report.brilliantCount++;
                        report.items.push_back({
                            MoveGrade::Brilliant, cx, cy, cid,
                            "Rhythmic Sync Chain",
                            "Clean 4-to-9 block sightline cadence that feels natural and readable for human players.",
                            false
                        });
                    }
                    else if (isHazardObject(cid) && dx >= 135.f && dx <= 300.f) {
                        report.greatCount++;
                    }
                    else {
                        report.goodCount++;
                    }
                }
            }

            int totalEvaluated = report.brilliantCount + report.greatCount + report.goodCount +
                                 report.inaccuracyCount + report.mistakeCount + report.blunderCount;
            if (totalEvaluated > 0) {
                float weighted = (
                    report.brilliantCount * 100.0f +
                    report.greatCount * 95.0f +
                    report.goodCount * 85.0f +
                    report.inaccuracyCount * 55.0f +
                    report.mistakeCount * 25.0f +
                    report.blunderCount * 0.0f
                ) / static_cast<float>(totalEvaluated);
                report.accuracyScore = std::clamp(weighted, 0.0f, 100.0f);
            }
        });

        return report;
    }

    int LevelAnalyzer::autoFixIssues(LevelEditorLayer* editor, EditorUI* ui) {
        if (!isEditorSafe(editor)) return 0;
        int fixedCount = 0;

        runSafely("LevelAnalyzer::autoFixIssues", [&]() {
            std::vector<GameObject*> objects;
            for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
                if (obj) objects.push_back(obj);
            }
            std::sort(objects.begin(), objects.end(), [](GameObject* a, GameObject* b) {
                return a->getPositionX() < b->getPositionX();
            });

            std::vector<GameObject*> toDelete;

            for (size_t i = 0; i < objects.size(); ++i) {
                auto* curr = objects[i];
                int cid = curr->m_objectID;

                // Fix out-of-bounds Y
                if (curr->getPositionY() < -90.f) {
                    curr->setPosition({ curr->getPositionX(), 15.f });
                    fixedCount++;
                }

                // Fix infinite 0-delay self-spawn loops
                if (cid == 1268) {
                    if (auto* eff = typeinfo_cast<EffectGameObject*>(curr)) {
                        if (eff->m_spawnDelay <= 0.001f && eff->m_groups) {
                            for (int g = 0; g < eff->m_groupCount; ++g) {
                                if (eff->m_groups[g] == eff->m_targetGroupID) {
                                    eff->m_spawnDelay = 0.25f;
                                    fixedCount++;
                                    break;
                                }
                            }
                        }
                    }
                }

                if (i + 1 < objects.size()) {
                    auto* next = objects[i + 1];
                    float dx = next->getPositionX() - curr->getPositionX();
                    float dy = std::abs(next->getPositionY() - curr->getPositionY());

                    // Push blind post-portal hazards forward for fair human sightline
                    if (isPortalObject(cid) && isHazardObject(next->m_objectID) && dx < 95.f && dy < 45.f) {
                        next->setPosition({ curr->getPositionX() + 120.f, next->getPositionY() });
                        fixedCount++;
                    }
                    // Queue duplicate stacked hazards for clean removal
                    else if (isHazardObject(cid) && isHazardObject(next->m_objectID) && dx < 4.f && dy < 4.f) {
                        toDelete.push_back(next);
                        fixedCount++;
                    }
                }
            }

            if (ui) {
                for (auto* dup : toDelete) {
                    ui->deleteObject(dup, false);
                }
                ui->updateButtons();
            }
        });

        return fixedCount;
    }

} // namespace maestro
