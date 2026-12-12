#pragma once

#include "viewmodel_model.h"

namespace dingosdk::overlay::detail {
// Slots 0..3 belong to ImGui, card/map pictures and mod icons. Allocate each
// renderer after the previous range so studio art cannot overwrite plugin SRVs.
inline constexpr unsigned plugin_image_first_slot = 4, plugin_image_slots = 96;
inline constexpr unsigned screen_look_slot = plugin_image_first_slot + plugin_image_slots, screen_look_slots = 3;
// Then a plugin's screen shader's one (screen_shader.h): its copy of the frame.
inline constexpr unsigned screen_shader_slot = screen_look_slot + screen_look_slots, screen_shader_slots = 1;
// Thunderstore icons for the Mod Manager page (store_icons.cpp), then a viewmodel's pictures (viewmodel.h).
inline constexpr unsigned store_icon_first_slot = screen_shader_slot + screen_shader_slots, store_icon_slots = 64;
// viewmodel::descriptor_slots (viewmodel.h, checked in overlay_internal.h): viewmodel.h brings in windows.h, and this
// header is also read by tests that do not want its macros.
inline constexpr unsigned viewmodel_first_slot = store_icon_first_slot + store_icon_slots,
                          viewmodel_slots = (viewmodel::max_materials * 3 + 5) * 2;
// The Animator Studio's: pack pictures, the game's frame for the fisheye, the MARKET's wall, sheet and cover preview.
inline constexpr unsigned studio_pack_slot = viewmodel_first_slot + viewmodel_slots;
inline constexpr unsigned studio_frame_slot = studio_pack_slot + 1;
inline constexpr unsigned studio_wall_slot = studio_frame_slot + 1;
inline constexpr unsigned studio_sheet_slot = studio_wall_slot + 1;
inline constexpr unsigned studio_cover_slot = studio_sheet_slot + 1;
inline constexpr unsigned overlay_descriptor_count = studio_cover_slot + 1;
static_assert(studio_pack_slot >= plugin_image_first_slot + plugin_image_slots);
static_assert(studio_pack_slot >= screen_look_slot + screen_look_slots);
static_assert(studio_pack_slot >= screen_shader_slot + screen_shader_slots);
static_assert(store_icon_first_slot >= screen_shader_slot + screen_shader_slots);
static_assert(studio_pack_slot >= viewmodel_first_slot + viewmodel_slots);
static_assert(overlay_descriptor_count == viewmodel_first_slot + viewmodel_slots + 5);
} // namespace dingosdk::overlay::detail
