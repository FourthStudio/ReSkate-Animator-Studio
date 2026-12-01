#include "Extension/AnimationStudio/editor_document.h"
#include <iostream>
#include <stdexcept>

using namespace dingosdk::anim_studio;
namespace {
void check(bool ok, const char* why) { if (!ok) throw std::runtime_error(why); }
EditorDocument opened(bool saved = true) {
    EditorDocument d;
    auto clip = std::make_shared<Clip>();
    clip->joints = 1;
    clip->times = {0, 1};
    clip->frames.resize(2);
    d.clip = clip;
    d.edits.name = "Ollie";
    d.edits.label = "Original";
    d.edits.pop = "low";
    d.edits.catch_at = 0.5f;
    d.edits.tracks = {{7, {{0}, {1}}}};
    if (saved) d.saved_as = "Ollie";
    d.remember_saved();
    return d;
}
void change(EditorDocument& d) {
    d.edits.name = "Renamed";
    d.edits.label = "Edited";
    d.edits.pop = "high";
    d.edits.start = 0.2f;
    d.edits.end = 0.8f;
    d.edits.catch_at = 0.6f;
    d.edits.crossfade = 0.7f;
    d.edits.catch_hold = 0.9f;
    d.edits.own_landing = true;
    d.edits.tracks[0].keys[0].offset = {1, 2, 3};
    d.undo.emplace_back();
    d.redo.emplace_back();
    d.dirty = true;
}
void discard_restores_the_whole_document_and_stops_the_next_prompt() {
    auto d = opened();
    const auto clip = d.clip;
    change(d);
    d.clip = std::make_shared<Clip>(); // a changed editing stance also changes the clip
    check(d.discard_changes(), "Discard failed");
    check(d.clip == clip && d.saved_as == "Ollie", "Discard lost the clip or saved identity");
    check(d.edits.name == "Ollie" && d.edits.label == "Original" && d.edits.pop == "low", "Metadata was not restored");
    check(d.edits.start == 0 && d.edits.end == -1 && d.edits.catch_at == 0.5f, "Timing was not restored");
    check(!d.edits.crossfade && !d.edits.catch_hold && !d.edits.own_landing, "Trick settings were not restored");
    check(d.edits.tracks[0].keys[0].offset == Vec3{}, "Key edits survived discard");
    check(!d.dirty && d.undo.empty() && d.redo.empty(), "Discard left unsaved edits or stale history");
    check(d.discard_changes() && !d.dirty, "Repeated discard created another save prompt");
}
void successful_save_advances_the_checkpoint() {
    auto d = opened();
    change(d);
    d.saved_as = "Renamed";
    d.remember_saved();
    check(!d.dirty, "Save did not clear dirty");
    d.edits.label = "Later";
    d.dirty = true;
    check(d.discard_changes() && d.edits.label == "Edited" && d.saved_as == "Renamed", "Discard went back past the latest save");
}
void never_saved_tricks_return_to_their_opening_state() {
    auto d = opened(false);
    change(d);
    check(d.discard_changes() && !d.dirty && d.saved_as.empty() && d.edits.name == "Ollie", "New trick did not return to its opening state");
}
void preview_keeps_the_original_document_and_checkpoint() {
    auto d = opened();
    change(d);
    auto kept = std::move(d);
    d = opened();
    d.edits.name = "Preview";
    d.remember_saved();
    d = std::move(kept);
    check(d.dirty && d.edits.name == "Renamed", "Preview lost the pending edits");
    check(d.discard_changes() && d.edits.name == "Ollie", "Preview replaced the original checkpoint");
}
void missing_checkpoint_preserves_unsaved_work() {
    EditorDocument d;
    d.edits.name = "Unsaved";
    d.dirty = true;
    check(!d.discard_changes() && d.dirty && d.edits.name == "Unsaved", "Missing checkpoint silently erased unsaved work");
}
}
int main() {
    try {
        discard_restores_the_whole_document_and_stops_the_next_prompt();
        successful_save_advances_the_checkpoint();
        never_saved_tricks_return_to_their_opening_state();
        preview_keeps_the_original_document_and_checkpoint();
        missing_checkpoint_preserves_unsaved_work();
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    std::cout << "editor document tests passed\n";
}
