#pragma once
#include "Engine/Core/Json/json.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// One of the Animator Studio's releases as GitHub describes it, and which of them the studio offers (studio_update.h).
namespace dingosdk::anim_studio::update {
struct Release {
    std::string tag, title, notes, page;
    std::string dll_url, dll_digest, sum_url; // its ReSkate.dll, the digest GitHub gives it ("sha256:..."), its .sha256 file
    std::uint64_t dll_size{};                 // 0 not given
    bool prerelease{};
};

inline std::vector<int> version_numbers(std::string_view v) {
    while (!v.empty() && (v.front() == 'v' || v.front() == 'V')) v.remove_prefix(1);
    v = v.substr(0, std::min(v.find('+'), v.find('-')));
    std::vector<int> out;
    int at = 0;
    bool any = false;
    for (const char c : v) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            at = std::min(at * 10 + (c - '0'), 1'000'000);
            any = true;
        } else if (c == '.') {
            out.push_back(at);
            at = 0;
            any = false;
        } else break;
    }
    if (any || !out.empty()) out.push_back(at);
    return out;
}
// Whether version `a` is newer than `b` ("1.2" over "1.1.9"; what is after a - or + is not compared).
inline bool newer(std::string_view a, std::string_view b) noexcept {
    try {
        const auto x = version_numbers(a), y = version_numbers(b);
        if (x.empty() || y.empty()) return false;
        for (std::size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
            const int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
            if (p != q) return p > q;
        }
        return false;
    } catch (...) {
        return false;
    }
}

inline Release read_release(const Json& j) {
    const auto text = [](const Json& from, const char* key) {
        return from.contains(key) && from[key].is_string() ? from[key].string() : std::string{};
    };
    Release out;
    out.tag = text(j, "tag_name");
    out.title = text(j, "name");
    out.notes = text(j, "body");
    out.page = text(j, "html_url");
    out.prerelease = j.contains("prerelease") && j["prerelease"].is_boolean() && j["prerelease"].get<bool>();
    if (!j.contains("assets") || !j["assets"].is_array()) return out;
    const auto& assets = j["assets"];
    for (std::size_t i = 0; i < assets.size(); ++i) {
        const auto& asset = assets[i];
        const auto name = text(asset, "name");
        if (name == "ReSkate.dll") {
            out.dll_url = text(asset, "browser_download_url");
            out.dll_digest = text(asset, "digest");
            if (asset.contains("size") && asset["size"].is_number_unsigned()) out.dll_size = asset["size"].get<std::uint64_t>();
        }
        if (name == "ReSkate.dll.sha256") out.sum_url = text(asset, "browser_download_url");
    }
    return out;
}

// Whether ReSkate's newest release is one the studio does not have yet. `base` is the ReSkate the studio is built on, and
// `newest_first` ReSkate's release versions as GitHub lists them ("20261222", "20261221-Hotfix").
inline bool reskate_is_ahead(std::string_view base, std::span<const std::string> newest_first) {
    if (base.empty() || newest_first.empty() || newest_first.front() == base) return false;
    if (std::find(newest_first.begin(), newest_first.end(), base) != newest_first.end()) return true;
    // Not in the list: by the day they are named after.
    const auto day = [](std::string_view v) {
        v = v.substr(0, v.find('-'));
        return v.size() == 8 && std::all_of(v.begin(), v.end(), [](unsigned char c) { return std::isdigit(c) != 0; }) ? v : std::string_view{};
    };
    const auto newest = day(newest_first.front()), own = day(base);
    return !newest.empty() && !own.empty() && newest > own;
}

// The highest version in GitHub's list of releases, pre-release or not, that has a ReSkate.dll to install. By version: the
// list is in the order they were made, and a fix for an older version can be made after a newer one.
inline std::optional<Release> newest_release(const Json& list) {
    std::optional<Release> newest;
    if (!list.is_array()) return newest;
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& j = list[i];
        if (j.contains("draft") && j["draft"].is_boolean() && j["draft"].get<bool>()) continue;
        auto release = read_release(j);
        if (release.dll_url.empty() || version_numbers(release.tag).empty()) continue;
        if (!newest || newer(release.tag, newest->tag)) newest = std::move(release);
    }
    return newest;
}
}
