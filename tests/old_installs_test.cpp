// Earlier Setups' folders (src/setup/old_installs.h): the compiled-in known-files table, the folders the Setups used,
// and the game handed to re-kit's clear_old_installs. Twins only, under the work folder given.
#include "own_home.h"
#include <rekit/family.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "setup/old_installs.h"

#include <rekit/hash.h>
#include <rekit/old_install.h>

namespace fs = std::filesystem;
namespace setup = chr::setup;

static int failures = 0;
#define EXPECT(c) \
    do { \
        if (!(c)) ++failures, std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); \
    } while (0)

static void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}
static std::string sum_of(const std::string& s) { return rekit::sha256_hex(reinterpret_cast<const uint8_t*>(s.data()), s.size()); }

// The table: read whole, the program with each pre-record release's sum, its SDL and licence there.
static void table() {
    std::string why;
    const std::vector<rekit::ManifestEntry>& t = setup::known_files(&why);
    EXPECT(why.empty() && t.size() >= 20);
    auto sums = [&](const std::string& name) { return std::count_if(t.begin(), t.end(), [&](const rekit::ManifestEntry& e) { return e.path == name; }); };
    std::printf("table: %zu lines; chi.exe %td sums, SDL3.dll %td\n", t.size(), sums("chi.exe"), sums("SDL3.dll"));
    EXPECT(sums("chi.exe") == 3 && sums("SDL3.dll") >= 1 && sums("LICENSE") >= 1);
    EXPECT(std::none_of(t.begin(), t.end(), [](const rekit::ManifestEntry& e) { return e.path.rfind("install/", 0) == 0; }));
}

// The folders: the old default and the family folder's under each base, the recorded root's, each once; the AppId.
static void folders() {
    const std::vector<std::string> f = setup::old_install_folders({"C:/PF", "C:/PF86", "", "C:/PF"}, "C:/PF/BattleTech");
    for (const std::string& s : f) std::printf("folder: %s\n", s.c_str());
    const auto n = [](const fs::path& p) { return p.lexically_normal().string(); };  // the system's separators
    const std::vector<std::string> want = {n(fs::path("C:/PF") / "Inception Rebuild"),
                                           n(fs::path("C:/PF") / "BattleTech" / "Inception Rebuild"),
                                           n(fs::path("C:/PF86") / "Inception Rebuild"),
                                           n(fs::path("C:/PF86") / "BattleTech" / "Inception Rebuild")};
    EXPECT(f == want);
    const rekit::OldInstallGame g = setup::old_install_game("u", {"a", "b"});
    EXPECT(g.key == "chi" && g.folders == std::vector<std::string>({"a", "b"}) &&
           g.app_ids == std::vector<std::string>({"{11AFD380-EF35-4002-81BC-7312A6971E0F}"}) && g.user_folder == "u" &&
           g.known_files.size() == setup::known_files().size() && g.players.empty());
}

// Through the kit: a recorded Setup twin cleared; a record-less one (chi-v0.1.0-1.0.1) keeps a program whose sum no
// release had.
static void cleared(const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    const fs::path recorded = work / "PF" / "Inception Rebuild", bare = work / "PF" / "BattleTech" / "Inception Rebuild";
    put(recorded / "chi.exe", "a later program"), put(recorded / "unins000.dat", "inno");
    put(recorded / "rebuild-files.sha256", sum_of("a later program") + "  chi.exe\n");
    put(bare / "chi.exe", "a program no release shipped"), put(bare / "unins000.exe", "inno");
    rekit::OldInstallGame g = setup::old_install_game("", {recorded.string(), bare.string()});
    g.registered = [] { return std::vector<fs::path>{}; };
    const std::vector<rekit::OldInstall> r = rekit::clear_old_installs(g, (work / "new").string());
    for (const rekit::OldInstall& o : r) std::printf("  %s\n", rekit::old_install_log(o, "Inception Rebuild").c_str());
    EXPECT(r.size() == 2 && !fs::exists(recorded) && fs::exists(bare / "chi.exe"));
    if (r.size() == 2) EXPECT(r[1].by_name && r[1].kept == std::vector<std::string>({"chi.exe"}));
    fs::remove_all(work, ec);
}

int main(int argc, char** argv) {
    if (argc != 2) return std::fprintf(stderr, "usage: old_installs_test WORK\n"), 2;
    rekit::use_family(rekit::kBattleTechFamily);
    const std::vector<rekit_test::RealPlace> real = rekit_test::watch({"Inception Rebuild"});
    const rekit_test::UserFolders own(fs::path(argv[1]).parent_path() / (fs::path(argv[1]).filename().string() + "-home"));
    if (!own.ok()) return std::fprintf(stderr, "refused: %s\n", own.why().c_str()), 1;
    table();
    folders();
    cleared(argv[1]);
    for (const std::string& c : rekit_test::changed(real)) ++failures, std::fprintf(stderr, "FAILED a real user folder changed: %s\n", c.c_str());
    std::printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
