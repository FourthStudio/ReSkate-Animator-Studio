#pragma once
#include "anim_core.h"
#include <deque>
#include <memory>
#include <utility>

namespace dingosdk::anim_studio {
struct History {
    std::vector<Track> tracks;
    float start{}, end{-1};
    std::optional<float> catch_at;
    std::optional<float> crossfade;
};

// The whole document is kept across previews, including the last successful save/open.
// Undo only covers posing and timing; discard must also restore names and trick settings.
struct EditorDocument {
    std::shared_ptr<const Clip> clip;
    Animation edits;
    std::string saved_as;
    bool dirty{};
    std::deque<History> undo, redo;
    struct Checkpoint {
        std::shared_ptr<const Clip> clip;
        Animation edits;
        std::string saved_as;
    };
    std::optional<Checkpoint> checkpoint;

    void remember_saved() {
        checkpoint = Checkpoint{clip, edits, saved_as};
        dirty = false;
    }
    bool discard_changes() {
        if (!dirty) return true;
        if (!checkpoint) return false;
        // Copy before changing the live document: a failed allocation leaves the edits intact.
        auto restored = *checkpoint;
        clip = std::move(restored.clip);
        edits = std::move(restored.edits);
        saved_as = std::move(restored.saved_as);
        undo.clear();
        redo.clear();
        dirty = false;
        return true;
    }
};
}
