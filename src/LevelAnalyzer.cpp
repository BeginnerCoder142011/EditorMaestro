#include "LevelAnalyzer.hpp"
#include "SafeGuard.hpp"
#include <Geode/binding/SpawnTriggerGameObject.hpp>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace maestro {

    namespace {
        int getObjectGroupAt(GameObject* obj, int index) {
            if (!obj || !obj->m_groups || index < 0 || index >= obj->m_groupCount || index >= 10) {
                return 0;
            }
            auto& groups = *obj->m_groups;
            return static_cast<int>(groups[index]);
        }

        bool isSpikeOrHazard(int id) {
            return (id == 8 || id == 9 || id == 39 || id == 103 || id == 135 ||
                    id == 177 || id == 178 || id == 179 || id == 216 || id == 421);
        }

        bool isSpeedPortal(int id) {
            return (id == 200 || id == 201 || id == 202 || id == 203 || id == 1334);
        }

        bool isGamemodePortal(int id) {
            return (id == 12 || id == 13 || id == 47 || id == 111 ||
                    id == 660 || id == 745 || id == 1331 || id == 1933);
        }

        bool isTriggerObject(int id) {
            return (id == 29 || id == 30 || id == 105 || id == 744 ||
                    id == 899 || id == 901 || id == 915 || id == 1006 ||
                    id == 1007 || id == 1049 || id == 1268 || id == 1346 ||
                    id == 1347 || id == 1520 || id == 1585 || id == 1595 ||
                    id == 1611 || id == 1616 || id == 1814 || id == 1817 ||
                    id == 1912 || id == 1914 || id == 2067 || id == 2905);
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

    LevelReport LevelAnalyzer::analyze(LevelEditorLayer* editor) {
        LevelReport report;
        if (!isEditorSafe(editor)) return report;

        runSafely("LevelAnalyzer::analyze", [&]() {
            std::vector<GameObject*> objects;
            objects.reserve(editor->m_objects->count());

            std::unordered_set<int> usedTargetGroups;
            std::unordered_map<std::string, GameObject*> seenPositionAndId;
            std::vector<GameObject*> hazards;
            std::vector<GameObject*> portals;

            for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
                if (!obj) continue;
                objects.push_back(obj);

                for (int i = 0; i < obj->m_groupCount && i < 10; ++i) {
                    int gid = getObjectGroupAt(obj, i);
                    if (gid > 0) usedTargetGroups.insert(gid);
                }

                int id = obj->m_objectID;
                auto pos = obj->getPosition();

                // 1. Overlapping identical objects -> Blunder (lag & z-fighting)
                std::string key = fmt::format("{}:{:.1f}:{:.1f}", id, pos.x, pos.y);
                if (seenPositionAndId.contains(key)) {
                    report.blunderCount++;
                    report.items.push_back({
                        MoveGrade::Blunder,
                        "Duplicate Stacked Object",
                        fmt::format("Object ID {} is stacked directly on top of itself at ({:.0f}, {:.0f}), causing lag and flicker.", id, pos.x, pos.y),
                        pos,
                        obj
                    });
                } else {
                    seenPositionAndId[key] = obj;
                }

                if (isSpikeOrHazard(id)) hazards.push_back(obj);
                if (isSpeedPortal(id) || isGamemodePortal(id)) portals.push_back(obj);

                // 2. Trigger & Spawn Loop Validation
                if (isTriggerObject(id)) {
                    if (auto* eff = typeinfo_cast<EffectGameObject*>(obj)) {
                        int targetGroup = eff->m_targetGroupID;

                        // Spawn Trigger (ID 1268) infinite zero-delay loop -> Crash Blunder
                        if (id == 1268 && targetGroup > 0) {
                            if (auto* spawnObj = typeinfo_cast<SpawnTriggerGameObject*>(obj); spawnObj && spawnObj->m_spawnDelay <= 0.001f) {
                                bool selfTriggers = false;
                                for (int i = 0; i < obj->m_groupCount && i < 10; ++i) {
                                    if (getObjectGroupAt(obj, i) == targetGroup) {
                                        selfTriggers = true;
                                        break;
                                    }
                                }
                                if (selfTriggers) {
                                    report.blunderCount++;
                                    report.items.push_back({
                                        MoveGrade::Blunder,
                                        "Infinite 0s Spawn Loop (Crash Risk)",
                                        fmt::format("Spawn trigger on Group {} triggers itself with 0.00s delay—will freeze/crash GD on playtest!", targetGroup),
                                        pos,
                                        obj
                                    });
                                }
                            }
                        }

                        // Move Trigger (ID 901) with extreme duration or zero target
                        if (id == 901 && targetGroup == 0) {
                            report.mistakeCount++;
                            report.items.push_back({
                                MoveGrade::Mistake,
                                "Unassigned Move Trigger",
                                "Move trigger has Target Group 0 and moves nothing.",
                                pos,
                                obj
                            });
                        } else if (id == 901 && eff->m_duration > 30.0f) {
                            report.inaccuracyCount++;
                            report.items.push_back({
                                MoveGrade::Inaccuracy,
                                "Overly Long Move Duration",
                                fmt::format("Move trigger duration is {:.1f}s; consider shorter transitions for tighter sync.", eff->m_duration),
                                pos,
                                obj
                            });
                        }
                    }
                }
            }

            // 3. Blind Transition Check (Portal immediately followed by hazard within 110 units)
            for (auto* portal : portals) {
                auto pPos = portal->getPosition();
                bool blindHazardFound = false;
                for (auto* haz : hazards) {
                    auto hPos = haz->getPosition();
                    float dx = hPos.x - pPos.x;
                    float dy = std::abs(hPos.y - pPos.y);
                    if (dx > 0.0f && dx < 110.0f && dy < 75.0f) {
                        blindHazardFound = true;
                        report.mistakeCount++;
                        report.items.push_back({
                            MoveGrade::Mistake,
                            "Unfair Blind Transition",
                            fmt::format("Hazard placed only {:.0f}px after a portal—give players at least 120px reaction sightline.", dx),
                            hPos,
                            haz
                        });
                        break;
                    }
                }
                if (!blindHazardFound) {
                    report.greatCount++;
                }
            }

            // 4. Reward clean, well-spaced sections as Brilliant / Good
            if (!objects.empty() && report.blunderCount == 0 && report.mistakeCount == 0) {
                report.brilliantCount++;
                report.items.insert(report.items.begin(), {
                    MoveGrade::Brilliant,
                    "Clean Sightlines & Safe Triggers",
                    "Zero crash loops or blind portal transitions detected across your layout!",
                    objects.front()->getPosition(),
                    nullptr
                });
            } else if (!objects.empty()) {
                report.goodCount += std::max(1, static_cast<int>(objects.size() / 25));
            }

            // Compute Chess.com-style 0% - 100% Accuracy Score
            float totalEvents = static_cast<float>(
                report.brilliantCount + report.greatCount + report.goodCount +
                report.inaccuracyCount + report.mistakeCount + report.blunderCount
            );
            if (totalEvents > 0.0f) {
                float weighted = (report.brilliantCount * 1.0f) +
                                 (report.greatCount * 0.96f) +
                                 (report.goodCount * 0.88f) +
                                 (report.inaccuracyCount * 0.55f) +
                                 (report.mistakeCount * 0.25f) +
                                 (report.blunderCount * 0.0f);
                report.accuracyScore = std::clamp((weighted / totalEvents) * 100.0f, 0.0f, 100.0f);
            }
        });

        return report;
    }

    int LevelAnalyzer::autoFixIssues(LevelEditorLayer* editor, EditorUI* ui) {
        if (!isEditorSafe(editor)) return 0;
        int fixedCount = 0;

        runSafely("LevelAnalyzer::autoFixIssues", [&]() {
            std::unordered_set<std::string> seenPositionAndId;
            std::vector<GameObject*> toDelete;

            for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
                if (!obj) continue;
                int id = obj->m_objectID;
                auto pos = obj->getPosition();

                // Fix 1: Remove duplicate overlapping objects
                std::string key = fmt::format("{}:{:.1f}:{:.1f}", id, pos.x, pos.y);
                if (seenPositionAndId.contains(key)) {
                    toDelete.push_back(obj);
                    fixedCount++;
                    continue;
                }
                seenPositionAndId.insert(key);

                // Fix 2: Patch infinite 0s spawn trigger crash loops to safe 0.25s delay
                if (id == 1268) {
                    if (auto* spawnObj = typeinfo_cast<SpawnTriggerGameObject*>(obj); spawnObj && spawnObj->m_spawnDelay <= 0.001f) {
                        int targetGroup = spawnObj->m_targetGroupID;
                        bool selfTriggers = false;
                        for (int i = 0; i < obj->m_groupCount && i < 10; ++i) {
                            if (getObjectGroupAt(obj, i) == targetGroup) {
                                selfTriggers = true;
                                break;
                            }
                        }
                        if (selfTriggers) {
                            spawnObj->m_spawnDelay = 0.25f;
                            fixedCount++;
                        }
                    }
                }
            }

            for (auto* dup : toDelete) {
                editor->removeObject(dup, false);
            }

            if (ui) {
                ui->updateButtons();
            }
        });

        return fixedCount;
    }

} // namespace maestro
