#include "studio_launcher_guard.h"
#include "studio_update.h"
#include "Engine/Core/Log/logging.h"
#include "Engine/Core/Platform/user_data_paths.h"
#include "Extension/UI/Overlay/overlay.h"
#include <Windows.h>
#include <array>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <mutex>
#include <optional>
#include <stdexcept>

namespace dingosdk::anim_studio::launcher_guard {
namespace {
namespace fs = std::filesystem;
constexpr ULONGLONG look_every_ms = 5000;

struct Shared {
    std::mutex mutex;
    ULONGLONG next_look{};
    std::optional<fs::file_time_type> read_at; // the file as it was last read
    bool warning{}, launcher_open{}, told{}, put_away{};
    std::string error;
};
Shared& shared() {
    static auto* value = new Shared;
    return *value;
}
// The launcher is beside Skate.exe, and its settings beside it.
fs::path settings_file() {
    std::array<wchar_t, 32768> path{};
    const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!n || n >= path.size()) throw std::runtime_error("the game's folder could not be found");
    return user_data::launcher_settings(fs::path(std::wstring(path.data(), n)).parent_path());
}
Json read(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("the launcher's settings could not be read");
    return Json::parse(std::string{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()});
}
// Beside it first and then in its place, so the launcher never finds half a file.
void write(const fs::path& file, const Json& settings) {
    auto fresh = file;
    fresh += L".studio-new";
    {
        std::ofstream output(fresh, std::ios::binary | std::ios::trunc);
        output << settings.dump(2) << '\n';
        output.close();
        if (!output) throw std::runtime_error("the launcher's settings could not be written");
    }
    if (MoveFileExW(fresh.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return;
    const auto code = GetLastError();
    DeleteFileW(fresh.c_str());
    throw std::runtime_error(std::format("the launcher's settings could not be replaced (Windows error {})", code));
}
}

void tick() noexcept {
    try {
        if (!update::available()) return;
        auto& s = shared();
        std::lock_guard lock(s.mutex);
        const auto now = GetTickCount64();
        if (now < s.next_look) return;
        s.next_look = now + look_every_ms;
        const auto file = settings_file();
        std::error_code missing;
        const auto written = fs::last_write_time(file, missing);
        if (missing) {
            s.warning = false;
            s.read_at.reset();
            return;
        }
        if (s.read_at == written) return;
        const auto settings = read(file); // (half written: thrown, and read again at the next look)
        s.read_at = written;
        s.warning = puts_base_back(settings);
        s.launcher_open = stays_open(settings);
        if (!s.warning) {
            s.told = s.put_away = false;
            s.error.clear();
            return;
        }
        if (s.told) return;
        s.told = true;
        logging::log(logging::Level::warning, logging::Channel::runtime,
                     "Animator Studio: the launcher's \"Install ReSkate updates\" is on, so it will put base ReSkate back.");
        overlay::notify(overlay::NoticeLevel::warning, "ReSkate's launcher will remove the studio",
                        "\"Install ReSkate updates\" is on. Open the studio (F8) and choose KEEP THE STUDIO.");
    } catch (...) {}
}
bool warning() noexcept {
    auto& s = shared();
    std::lock_guard lock(s.mutex);
    return s.warning;
}
bool card_wanted() noexcept {
    auto& s = shared();
    std::lock_guard lock(s.mutex);
    return s.warning && !s.put_away;
}
void not_now() noexcept {
    auto& s = shared();
    std::lock_guard lock(s.mutex);
    s.put_away = true;
}
void keep_studio() noexcept {
    auto& s = shared();
    std::lock_guard lock(s.mutex);
    try {
        const auto file = settings_file();
        auto settings = read(file);
        settings["updates"] = false;
        write(file, settings);
        s.warning = s.told = s.put_away = false;
        s.error.clear();
        s.read_at.reset();
        logging::log(logging::Level::info, logging::Channel::runtime, "Animator Studio: the launcher's \"Install ReSkate updates\" turned off (KEEP THE STUDIO).");
        overlay::notify(overlay::NoticeLevel::info, "The studio stays",
                        s.launcher_open ? "ReSkate updates are off. The launcher is still open with the old setting: close it before you play again."
                                        : "ReSkate updates are off in ReSkate's launcher.");
    } catch (const std::exception& e) {
        try {
            s.error = e.what();
            logging::log(logging::Level::warning, logging::Channel::runtime, "Animator Studio: KEEP THE STUDIO did not work: {}", e.what());
        } catch (...) {}
    } catch (...) {}
}
std::string error() noexcept {
    try {
        auto& s = shared();
        std::lock_guard lock(s.mutex);
        return s.error;
    } catch (...) {
        return {};
    }
}
}
