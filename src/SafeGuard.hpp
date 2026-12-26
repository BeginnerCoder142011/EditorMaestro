#pragma once

#include <Geode/Geode.hpp>
#include <functional>
#include <string>

namespace maestro {

    // Crash-proof wrapper around editor operations: validates pointers and catches exceptions
    // so an unexpected object state never terminates Geometry Dash or Geode.
    template <typename Func>
    inline bool runSafely(std::string_view context, Func&& fn) {
        try {
            fn();
            return true;
        } catch (const std::exception& e) {
            geode::log::warn("[EditorMaestro] Caught exception in {}: {}", context, e.what());
            return false;
        } catch (...) {
            geode::log::warn("[EditorMaestro] Caught unknown fault in {}", context);
            return false;
        }
    }

    inline bool isEditorSafe(LevelEditorLayer* editor) {
        return editor != nullptr && editor->m_objects != nullptr && editor->m_levelSettings != nullptr;
    }

} // namespace maestro
