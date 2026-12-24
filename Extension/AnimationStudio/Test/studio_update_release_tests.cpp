#include "Extension/AnimationStudio/studio_launcher_guard.h"
#include "Extension/AnimationStudio/studio_update_release.h"
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using dingosdk::Json;
using namespace dingosdk::anim_studio::update;

void check(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
std::string release(const std::string& tag, bool prerelease, bool draft = false, const std::string& file = "ReSkate.dll") {
    const auto yes_no = [](bool on) { return std::string(on ? "true" : "false"); };
    return R"({"tag_name":")" + tag + R"(","name":"Animator Studio )" + tag + R"(","body":"notes","html_url":"page","prerelease":)" + yes_no(prerelease) +
           R"(,"draft":)" + yes_no(draft) + R"(,"assets":[{"name":")" + file + R"(","browser_download_url":"get/)" + tag +
           R"(","digest":"sha256:ab","size":59867648},{"name":")" + file + R"(.sha256","browser_download_url":"sum/)" + tag + R"("}]})";
}
std::string newest_tag(const std::string& list) {
    const auto found = newest_release(Json::parse("[" + list + "]"));
    return found ? found->tag : "none";
}
}

int main() {
    try {
        check(newer("2.1.8", "2.1.7") && newer("2.1.10", "2.1.9") && newer("2.2", "2.1.9"), "a higher version is newer");
        check(!newer("2.1.7", "2.1.7") && !newer("2.1.7", "2.1.8") && !newer("", "2.1.8"), "the same, a lower or no version is not newer");

        const auto one = read_release(Json::parse(release("2.1.8", true)));
        check(one.tag == "2.1.8" && one.title == "Animator Studio 2.1.8" && one.notes == "notes" && one.page == "page", "a release's words");
        check(one.dll_url == "get/2.1.8" && one.sum_url == "sum/2.1.8" && one.dll_digest == "sha256:ab" && one.dll_size == 59867648, "its ReSkate.dll");
        check(one.prerelease && !read_release(Json::parse(release("2.1.7", false))).prerelease, "whether GitHub marks it a pre-release");

        check(newest_tag(release("2.1.8", true) + "," + release("2.1.7", false)) == "2.1.8", "a pre-release over the full release before it");
        check(newest_tag(release("2.1.8", true) + "," + release("2.1.9", false)) == "2.1.9", "a full release over the pre-release before it");
        check(newest_tag(release("2.0.9", false) + "," + release("2.1.8", true)) == "2.1.8", "by version, not by the order GitHub lists them in");
        check(newest_tag(release("2.1.9", true, true) + "," + release("2.1.8", true)) == "2.1.8", "never a draft");
        check(newest_tag(release("2.1.9", true, false, "notes.txt") + "," + release("2.1.8", true)) == "2.1.8", "only one with a ReSkate.dll to install");
        check(newest_tag("") == "none" && !newest_release(Json::parse("{}")), "no release to offer");
        const std::vector<std::string> main{"20261222", "20261221-Hotfix", "20261221", "20261215"};
        check(!reskate_is_ahead("20261222", main), "the studio has main ReSkate's newest");
        check(reskate_is_ahead("20261215", main) && reskate_is_ahead("20261221-Hotfix", main), "main ReSkate has a newer one");
        check(reskate_is_ahead("20261209-Hotfix", main) && !reskate_is_ahead("20261230", main), "one not in the list, by its day");
        check(!reskate_is_ahead("", main) && !reskate_is_ahead("20261222", {}) && !reskate_is_ahead("2.1.4", main), "nothing said when it cannot be told");

        namespace guard = dingosdk::anim_studio::launcher_guard;
        check(guard::puts_base_back(Json::parse(R"({"updates":true})")) && guard::puts_base_back(Json::parse(R"({"offline":false})")),
              "ReSkate's launcher updates unless it is told not to");
        check(!guard::puts_base_back(Json::parse(R"({"updates":false})")), "updates off: the studio stays");
        check(guard::stays_open(Json::parse(R"({"close_on_launch":false})")) && !guard::stays_open(Json::parse("{}")), "a launcher left open behind the game");
        std::puts("Studio update release checks passed.");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
