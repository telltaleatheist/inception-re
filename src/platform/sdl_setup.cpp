#include "platform/sdl_setup.h"

#include "setup/old_installs.h"
#include "setup/setup.h"
#include "setup/versions.h"

#include <rekit/archive.h>
#include <rekit/family.h>
#include <rekit/family_root.h>
#include <rekit/files.h>
#include <rekit/game_folder.h>
#include <rekit/game_location.h>
#include <rekit/old_install.h>
#include <rekit/program_record.h>
#include <rekit/sdl/pickers.h>
#include <rekit/sdl/setup_screen.h>
#include <rekit/sdl/setup_serve.h>
#include <rekit/sdl/update.h>
#include <rekit/sources.h>
#include <rekit/status.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifndef CHR_VERSION
#define CHR_VERSION "dev"
#endif

namespace chr::platform {
namespace {

std::string program_dir() {
    const char* base = SDL_GetBasePath();
    return base ? base : "";
}

std::string json_text(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            char b[8];
            std::snprintf(b, sizeof b, "\\u%04x", static_cast<unsigned char>(c));
            o += b;
        } else {
            o += c;
        }
    }
    return o;
}

void say_error(bool setup_only, const std::string& why) {
    std::fprintf(stderr, "setup: %s\n", why.c_str());
    if (setup_only) {
        std::printf("{\"error\": \"%s\"}\n", json_text(why).c_str());
        std::fflush(stdout);
    }
}

std::string describe(const rekit::Found& f) {
    if (f.label == setup::kAmigaDisk)
        return "The Amiga version 2.3 of " + std::string(setup::kTitle) + ", on a disk image." +
               (f.detail.empty() ? "" : " " + f.detail);
    const std::string what = f.version.empty() ? " (another version than " + std::string(setup::kVersion) + " or " +
                                                     setup::kAmigaVersion + ")"
                                               : " (" + f.version + ")";
    return std::string(f.on_disk ? "An installed copy of " : "A download of ") + setup::kTitle + what + ".";
}

// The rebuild on the kit's screens: its title and its badge (data/setup/badge.png, beside the program;
// tools/package/ICONS.md). The look is the kit's, the same in every game (re-kit one_look).
// Nothing in it is the original game's.
rekit::sdl::Theme theme() {
    rekit::sdl::Theme t;
    t.header = "INCEPTION REBUILD";
    const std::filesystem::path badge = std::filesystem::path(program_dir()) / "data" / "setup" / "badge.png";
    std::error_code ec;
    if (std::filesystem::is_regular_file(badge, ec)) t.badge = badge.string();
    return t;
}

rekit::InstallKind install_kind();

// What stays in the game's folder across a folder update: the kit's own list (chi keeps nothing else there).
std::vector<std::string> stay_names() { return rekit::sdl::UpdateSource().stay; }

// The game's folder L (rekit::game_location, the kit's DESIGN.md "Where a game lives"), "" when none; why logged once.
std::string game_folder() {
    static bool said = false;
    const rekit::InstallKind kind = install_kind();
    const std::string self = rekit::self_path();
    const char* appimage = std::getenv("APPIMAGE");
    std::string program = self;
    if (kind == rekit::InstallKind::kAppImage) program = appimage ? appimage : "";
    else if (kind != rekit::InstallKind::kMacApp && !self.empty()) program = std::filesystem::path(self).parent_path().string();
    const rekit::GameLocation l = rekit::game_location(program, setup::kFolderKey, setup::kFolderName, kind,
                                                       kind == rekit::InstallKind::kWindowsSetupMachine, stay_names());
    if (!said) std::fprintf(stderr, "setup: the game's folder: %s (%s)\n", l.folder.empty() ? "none" : l.folder.c_str(), l.why.c_str());
    said = true;
    return l.folder;
}

// The game's folder's install/: where the setup puts the original's files; the player's folder's install/ when there
// is no game folder, or an AppImage's folder by that name holds other things and isn't marked as this game's.
std::string game_install(const std::string& user) {
    namespace fs = std::filesystem;
    const std::string folder = game_folder();
    if (folder.empty()) return setup::default_install(user);
    std::error_code ec;
    const fs::path l(folder);
    if (install_kind() == rekit::InstallKind::kAppImage && fs::exists(l, ec) && !fs::is_empty(l, ec) &&
        !fs::exists(l / rekit::kGameFolderMark, ec)) {
        static bool said = false;
        if (!said) std::fprintf(stderr, "setup: %s holds other things and is not this game's: the player's folder is used\n", folder.c_str());
        said = true;
        return setup::default_install(user);
    }
    return (l / "install").string();
}

// Once the original's files are set up in the game folder's install/: the folder marked as this game's
// (rekit::mark_game_folder, which judges it itself) and the family root recorded when it already sits in one.
void settle_game_folder(const std::string& install) {
    namespace fs = std::filesystem;
    const std::string folder = game_folder();
    std::error_code ec;
    if (folder.empty() || install.empty() || !fs::exists(install, ec) || !fs::equivalent(install, fs::path(folder) / "install", ec)) return;
    std::string error;
    if (!rekit::mark_game_folder(folder, setup::kFolderKey, stay_names(), &error))
        std::fprintf(stderr, "setup: %s is not marked as the game's folder: %s\n", folder.c_str(), error.c_str());
    const bool all_users = install_kind() == rekit::InstallKind::kWindowsSetupMachine;
    if (rekit::may_record_run(folder, all_users) &&
        !rekit::write_family_root({fs::path(folder).parent_path().string(), all_users ? "all" : "user", setup::kOriginalKey, ""}, &error))
        std::fprintf(stderr, "setup: couldn't record the family folder: %s\n", error.c_str());
}

// settings.ini's game_folder as written, "" when unset.
std::string game_folder_line(const std::string& user) {
    std::ifstream in(std::filesystem::path(user) / setup::kSettingsFile);
    std::string line, found;
    while (std::getline(in, line)) {
        const std::size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos || line.compare(start, 11, "game_folder") != 0) continue;
        const std::size_t eq = line.find_first_not_of(" \t", start + 11);
        if (eq == std::string::npos || line[eq] != '=') continue;
        found = line.substr(eq + 1);
        found.erase(0, std::min(found.size(), found.find_first_not_of(" \t")));
        while (!found.empty() && (found.back() == '\r' || found.back() == ' ' || found.back() == '\t')) found.pop_back();
    }
    return found;
}

// A game_folder inside one of the player's folder's earlier names (inception-re, crescent-hawks-rebuild), which
// settle_user_folder moved: pointed at the same place in the folder now (finding 6).
void repoint_old_user_folder(const std::string& user) {
    namespace fs = std::filesystem;
    const std::string at = game_folder_line(user);
    if (at.empty()) return;
    std::error_code ec;
    for (const std::string& old : setup::old_folders(user)) {
        const fs::path o = fs::path(old).lexically_normal(), g = fs::path(at).lexically_normal();
        const fs::path rel = g.lexically_relative(o);
        if (rel.empty() || rel.native().rfind(fs::path("..").native(), 0) == 0 || rel == ".") continue;
        const fs::path now = fs::path(user) / rel;
        if (!fs::exists(now, ec)) continue;
        if (setup::remember_folder(user, now.string()))
            std::fprintf(stderr, "setup: the game folder %s is now %s (the player's folder's earlier name)\n", at.c_str(), now.string().c_str());
        return;
    }
}

// The copy every earlier version set up in the player's folder's install/, moved once into the game folder's
// install/ (the kit's DESIGN.md, Existing installs): only one our setup made (its inception-install.txt), only while
// it is the one in use; a rename, or across disks a copy (room checked first) and the old one removed, never half
// moved; settings.ini pointed at the new place. One that can't move is read where it is.
void move_old_install(const std::string& user) {
    namespace fs = std::filesystem;
    const std::string from = setup::default_install(user), to = game_install(user);
    std::error_code ec;
    if (from.empty() || to == from || !fs::is_regular_file(fs::path(from) / setup::kInstallMarker, ec)) return;
    const std::string in_use = game_folder_line(user);
    if (!in_use.empty() && !fs::equivalent(in_use, from, ec)) return;
    if (fs::exists(to, ec) && !fs::is_empty(to, ec)) {
        std::fprintf(stderr, "setup: the game files stay in %s: %s is already there\n", from.c_str(), to.c_str());
        return;
    }
    fs::remove(to, ec);  // an empty one
    fs::create_directories(fs::path(to).parent_path(), ec);
    fs::rename(from, to, ec);
    if (ec) {  // another disk
        const rekit::CopyResult c = rekit::copy_folder(from, to);
        if (!c.ok) {
            std::fprintf(stderr, "setup: the game files are read where they are, %s: %s\n", from.c_str(),
                         c.no_space ? "not enough room to move them" : c.error.c_str());
            return;
        }
        fs::remove_all(from, ec);
        if (ec) std::fprintf(stderr, "setup: %s could not be removed after the move (%s)\n", from.c_str(), ec.message().c_str());
    }
    std::fprintf(stderr, "setup: moved the game files from %s into %s\n", from.c_str(), to.c_str());
    if (!in_use.empty() && !setup::remember_folder(user, to))
        std::fprintf(stderr, "setup: couldn't save the game folder in %s\n", setup::kSettingsFile);
}

// A player's own installed copy is read where it is (the kit's Game::in_place): a folder, or an Amiga disk image
// on disk. An archive is copied into the game's folder. Nothing is written into the copy.
std::string in_place(const rekit::Found& f) {
    namespace fs = std::filesystem;
    if (f.kind != rekit::Found::kInstall || !f.on_disk || !f.steps.empty()) return "";
    std::error_code ec;
    fs::path from = f.root.empty() ? fs::path(f.path) : (fs::path(f.path) / f.root).lexically_normal();
    if (from.filename().empty()) from = from.parent_path();  // a root ending '/'
    if (fs::is_directory(from, ec)) return from.string();
    if (fs::is_regular_file(from, ec)) {
        if (setup::check_install(from.string()).state != rekit::Status::kMissing) return from.string();  // a disk image
        if (setup::check_install(from.parent_path().string()).state != rekit::Status::kMissing) return from.parent_path().string();
    }
    return "";
}

// This game's recipe for the kit's setup, on its screen or on the launcher's. `known`: the folders a
// start knows besides the player's own (the remembered one, the build's), for --copies.
rekit::sdl::Game kit_game(const std::string& user, const std::vector<std::string>& known = {}) {
    rekit::sdl::Game g;
    g.id = setup::kId, g.title = setup::kTitle, g.folder_key = setup::kFolderKey, g.folder_name = setup::kFolderName;
    g.program = "BTECH.EXE";
    g.rules = setup::rules(), g.hints = setup::hints();
    // A fresh setup searches this computer first and offers the catalog's download only when it finds no copy.
    g.original_catalogs.assign(std::begin(setup::kOriginalCatalogs), std::end(setup::kOriginalCatalogs));
    g.catalog_keys = {setup::kCatalogKey}, g.original_key = setup::kOriginalKey;
    g.version = setup::release_tag(CHR_VERSION);
    const std::string pdir = program_dir();
    g.search = [user, pdir] {
        bool s = false;
        if (std::string found = setup::find_install({game_install(user)}, user, pdir, &s); !found.empty()) return found;
        return setup::find_download();
    };
    g.in_place = in_place;
    g.describe = describe;
    // The Amiga's disk image, which the kit's walk can't read: offered like any copy.
    g.find = [](const std::string& path, rekit::Found* out) {
        *out = setup::find_amiga(path);
        return out->kind != rekit::Found::kNothing;
    };
    const std::string zip = rekit::archives_supported() ? "a download, " : "";
    g.pick_words = zip + "an Amiga disk image (.adf), or BTECH.EXE";
    g.find_sub = rekit::archives_supported() ? "A download (.zip), an Amiga disk (.adf) or BTECH.EXE"
                                             : "An Amiga disk (.adf), or BTECH.EXE in an installed copy";
    g.find_show = std::string(rekit::archives_supported() ? "a download (.zip, .7z), " : "") +
                  "an Amiga disk image (.adf) or a folder where it's installed";
    // What can't be offered: named, in place of the kit's "No copy".
    g.recognise = [](const std::string& path) {
        try {
            std::string note;
            if (setup::find_amiga(path, &note).kind == rekit::Found::kNothing && !note.empty()) return note;
            setup::OtherCopy other;
            if (setup::find_other_copy(path, &other)) return other.note();
        } catch (...) {
        }
        return std::string();
    };
    g.install = [](const rekit::Found& f, const std::string& out, const std::string&,
                   const rekit::sdl::ProgressFn& progress) {
        const setup::Installed r = setup::install(f, out, [&](double at, const std::string& file) {
            return progress(rekit::sdl::Progress{"Copying the game files", at, file});
        });
        rekit::sdl::InstallResult o;
        o.ok = r.ok, o.cancelled = r.cancelled, o.install_dir = r.dir;
        o.summary = r.ok          ? std::string(setup::kTitle) + " is set up: " + std::to_string(r.files) +
                                        " files copied into " + r.dir + "."
                    : r.cancelled ? "Stopped. Nothing was changed."
                                  : "Nothing was copied: " + r.error;
        return o;
    };
    g.copies = [user, pdir, known](const rekit::sdl::SetupOptions& o) {
        std::vector<rekit::sdl::CopyRow> rows;
        for (const setup::Copy& c : setup::copies(o.in_use, known, user, pdir)) {
            rekit::sdl::CopyRow row;
            row.path = c.path, row.data = c.data, row.in_use = c.in_use, row.missing = c.missing;
            rows.push_back(std::move(row));
        }
        return rows;
    };
    return g;
}

// The kit's screen with this game's recipe: the find offered or looked for,
// copied in; the game's folder, or "".
std::string run_screen(bool setup_only, bool scripted, const std::string& found, bool searched,
                       const std::string& user, int* exit) {
    // (setup_only: --setup, the launcher's: its errors as JSON and no PLAY; the menu's CHANGE has PLAY.)
    const rekit::sdl::Game g = kit_game(user);
    rekit::sdl::SetupOptions o;
    o.hidden = setup_unattended(scripted);
    o.user_folder = user, o.default_out = game_install(user), o.program_dir = program_dir();
    // Found by the search. A first start (no game folder chosen yet) leaves it to the kit's own first-start search,
    // which sets that copy up at once; after a chosen folder went missing it is offered (finding 3).
    if (searched) {
        if (!game_folder_line(user).empty()) o.look_first = found;
    } else if (!found.empty()) {
        // A copy with files missing is never played from here (finding 2): no PLAY, the setup opens on it.
        o.in_use = found, o.play_button = !setup_only && setup::check_install(found).state == rekit::Status::kReady;
    }
    const rekit::sdl::SetupResult r = rekit::sdl::run_setup(g, theme(), o);
    *exit = r.exit;
    if (r.exit == rekit::kSetupFailed) say_error(setup_only, r.error);
    return r.exit == rekit::kSetupReady ? r.install_dir : std::string();
}

// What a test names as the player's pick (CHR_SETUP_PICK), walked by the kit
// and copied into the player's folder. "" with `why` when not.
std::string take_copy(const std::string& picked, const std::string& user, std::string* why) {
    std::string note;
    const rekit::Found f = setup::find_game(picked, &note);
    std::printf("setup: looked at %s: %s\n", picked.c_str(),
                f.kind == rekit::Found::kNothing ? "nothing" : f.version.empty() ? "another version" : f.version.c_str());
    if (!f.detail.empty() && note.empty()) std::fprintf(stderr, "%s", f.detail.c_str());
    if (!note.empty()) std::printf("setup: %s\n", note.c_str());
    if (f.kind != rekit::Found::kInstall) {
        setup::OtherCopy other;
        if (!note.empty()) *why = note;
        else if (setup::find_other_copy(picked, &other)) *why = other.note();
        else *why = "No copy of " + std::string(setup::kTitle) + " was found in " + picked + ".";
        return "";
    }
    if (const std::string own = in_place(f); !own.empty()) {
        std::printf("setup: your copy is read where it is: %s\n", own.c_str());
        return own;
    }
    const setup::Installed r = setup::install(f, game_install(user));
    if (!r.ok) {
        *why = r.error;
        return "";
    }
    std::printf("setup: copied %d files into %s\n", r.files, r.dir.c_str());
    return r.dir;
}

#if defined(_WIN32)
// Whether the Setup's uninstall record under `root` (tools/package/installer.iss's AppId) names `folder`.
bool setup_record_names(HKEY root, const std::filesystem::path& folder) {
    HKEY key;
    if (RegOpenKeyExW(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{11AFD380-EF35-4002-81BC-7312A6971E0F}_is1", 0,
                      KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
        return false;
    wchar_t value[4096] = {};
    DWORD size = sizeof(value) - sizeof(wchar_t), type = 0;
    const bool read = RegQueryValueExW(key, L"InstallLocation", nullptr, &type, reinterpret_cast<BYTE*>(value), &size) ==
                          ERROR_SUCCESS &&
                      type == REG_SZ;
    RegCloseKey(key);
    std::error_code ec;
    return read && std::filesystem::equivalent(std::filesystem::path(value), folder, ec);
}
#endif

// How this program was installed, for the menu's UPDATES (rekit/update.h): a build that is no release is never
// updated; a Mac app; the Setup's install (its uninstaller beside the program), for this user or every user; an
// AppImage; else the folder a zip or tarball was unpacked into.
rekit::InstallKind install_kind() {
    using K = rekit::InstallKind;
    if (setup::release_tag(CHR_VERSION).empty()) return K::kDevelopment;
    const std::string self = rekit::self_path();
    if (self.empty()) return K::kUnknown;
    const std::filesystem::path dir = std::filesystem::path(self).parent_path();
#if defined(__APPLE__)
    const std::filesystem::path contents = dir.parent_path();
    return dir.filename() == "MacOS" && contents.filename() == "Contents" && contents.parent_path().extension() == ".app"
               ? K::kMacApp
               : K::kUnknown;
#elif defined(_WIN32)
    std::error_code ec;
    if (!std::filesystem::exists(dir / "unins000.exe", ec)) return K::kFolder;
    if (setup_record_names(HKEY_CURRENT_USER, dir)) return K::kWindowsSetupUser;
    return setup_record_names(HKEY_LOCAL_MACHINE, dir) ? K::kWindowsSetupMachine : K::kUnknown;
#else
    const char* appimage = std::getenv("APPIMAGE");
    return appimage && *appimage && self == appimage ? K::kAppImage : K::kFolder;
#endif
}

// The release's file an install of this kind updates from (tools/build_package.py names them; the kit's DESIGN.md,
// Release file names): Inception-v<X.Y.Z>-<platform>, Inception-Setup-v<X.Y.Z>.exe. The signed catalog's "files" win
// over these.
std::string release_file(rekit::InstallKind kind) {
    using K = rekit::InstallKind;
    switch (kind) {
    case K::kWindowsSetupUser:
    case K::kWindowsSetupMachine: return "Inception-Setup-v{version}.exe";
    case K::kMacApp: return "Inception-v{version}-mac.dmg";
    case K::kAppImage: return "Inception-v{version}-x86_64.AppImage";
#if defined(_WIN32)
    case K::kFolder: return "Inception-v{version}-win64.zip";
#else
    case K::kFolder: return "Inception-v{version}-linux-x86_64.tar.gz";
#endif
    default: return "";
    }
}

// A test hook without the test's own player folder: why it is refused, else "".
std::string hook_without_folder() {
    const char* own = std::getenv("CHR_DATA_DIR");
    if (own && *own) return "";
    for (const char* hook : {"CHR_SETUP_PICK", "REKIT_SETUP_GO"})
        if (const char* v = std::getenv(hook); v && *v)
            return std::string(hook) + " is a test's: it copies a game into the player's folder, so it "
                                       "needs CHR_DATA_DIR to name the test's own (docs/setup.md). Nothing was done.";
    return "";
}

// What is wrong with a served ask's arguments, else "". The kit takes an ask with arguments it
// doesn't know, and a --folder without its folder would install into the default one.
std::string wrong_ask(const std::vector<std::string>& args) {
    const std::string& ask = args[0];
    const std::size_t n = args.size();
    // A verb not listed here (--shared, as chi lists no source files, or one a later launcher asks) gets the kit's
    // answer, "not a setup this game answers", exit 2, here, before the player's folder is made or an old-name one moved.
    if (ask != "--describe" && ask != "--search" && ask != "--copies" && ask != "--look" && ask != "--install")
        return "not a setup this game answers";
    if (ask == "--describe" || ask == "--search" || ask == "--copies")
        return n == 1 ? "" : "--setup " + ask + " takes nothing after it.";
    if (n < 2 || args[1].empty()) return "--setup " + ask + " needs the pick.";
    if (ask == "--look") return n == 2 ? "" : "--setup --look takes the pick and nothing after it.";
    if (n == 2 || (n == 4 && args[2] == "--folder" && !args[3].empty())) return "";
    return "--setup --install takes the pick, then --folder and a folder or nothing.";
}

// A served ask that isn't answered: its last line and exit.
int refuse_ask(const std::string& why) {
    rekit::SetupMessage m;
    m.done = true, m.summary = why;
    std::printf("%s\n", rekit::setup_message_json(m).c_str());
    std::fflush(stdout);
    std::fprintf(stderr, "setup: %s\n", why.c_str());
    return rekit::kSetupFailed;
}

}  // namespace

rekit::sdl::Game setup_kit_game(const std::string& user) { return kit_game(user); }

bool setup_unattended(bool scripted) {
    if (scripted || std::getenv("CHR_HIDDEN")) return true;
    const char* driver = std::getenv("SDL_VIDEO_DRIVER");
    return driver && (!std::strcmp(driver, "offscreen") || !std::strcmp(driver, "dummy"));
}

std::function<void(const std::string& text)>& message_box() {
    static std::function<void(const std::string&)> box = [](const std::string& text) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, theme().header.c_str(), text.c_str(), nullptr);
    };
    return box;
}

void tell_player(const std::string& text, bool unattended) {
    std::fprintf(stderr, "chr: %s\n", text.c_str());
    if (!unattended) message_box()(text);
}

int guarded(const std::function<int()>& work, const std::function<bool()>& setup_only,
            const std::function<bool()>& unattended) {
    try {
        return work();
    } catch (const std::exception& e) {
        const std::string why = std::string("The game can't start: ") + e.what();
        if (!setup_only()) {
            tell_player(why, unattended());
            return 1;
        }
        say_error(true, why);
        if (!unattended()) message_box()(why);
        return rekit::kSetupFailed;
    }
}

void tell_left_saves(const std::string& user, const setup::PageText& page, bool unattended) {
    const std::string left = setup::left_saves(user, page);
    if (left.empty()) return;
    std::error_code ec;
    const bool set_up = std::filesystem::exists(std::filesystem::path(user) / setup::kSettingsFile, ec);
    const setup::BroughtSaves b = setup::bring_saves(left, user);
    const auto list = [](const std::vector<std::string>& names) {
        std::string s;
        for (const std::string& n : names) s += (s.empty() ? "" : ", ") + n;
        return s;
    };
    std::string text = "Saved games from version 1.0.0 were in " + left + ".";
    if (!b.copied.empty()) text += " Copied into " + user + ": " + list(b.copied) + ". That folder is left as it was.";
    if (!b.failed.empty())
        text += " Not copied (" + list(b.failed) + "): copy them from the first folder to " + user + " to go on with them.";
    if (b.copied.empty() && b.failed.empty()) return;
    tell_player(text, unattended || set_up);
}

void bring_dos_saves(const std::string& game, const std::string& saves) {
    const setup::BroughtSaves b = setup::bring_saves(game, saves);
    for (const std::string& n : b.copied)
        std::fprintf(stderr, "setup: the original's save %s copied from %s into %s (left there as it was)\n", n.c_str(),
                     game.c_str(), saves.c_str());
    for (const std::string& n : b.kept)
        std::fprintf(stderr, "setup: the original's save %s stays in %s; the game plays yours in %s\n", n.c_str(),
                     game.c_str(), saves.c_str());
    for (const std::string& n : b.failed)
        std::fprintf(stderr, "setup: the original's save %s in %s could not be copied; tried again next start\n", n.c_str(),
                     game.c_str());
}

bool setup_hooks_allowed(bool setup_only) {
    const std::string why = hook_without_folder();
    if (!why.empty()) say_error(setup_only, why);
    return why.empty();
}

int print_setup_status(const std::string& given, const std::string& builtin, const std::string& data_dir) {
    // Anything else printed while answering goes to stderr: stdout carries the one JSON line.
    std::fflush(stdout);
    rekit::Status st;
    try {
        const std::string user = data_dir.empty() ? setup::user_folder() : data_dir;
        const std::vector<std::string> known =
            given.empty() ? std::vector<std::string>{setup::remembered_folder(user), builtin} : std::vector<std::string>{given};
        st = setup::status(known, user, program_dir(), CHR_VERSION);
    } catch (const std::exception& e) {  // a name nothing can be made of: answered all the same
        st.game = setup::kId, st.version = CHR_VERSION, st.note = std::string("the folders can't be read: ") + e.what();
    }
    st.setup = rekit::sdl::served_setup(kit_game(""));  // serve_game_setup answers the launcher (kServedShared with --shared)
    std::printf("%s\n", rekit::status_json(st).c_str());
    std::fflush(stdout);
    return 0;
}

std::string settled_user_folder() {
    char* pref = SDL_GetPrefPath(rekit::family().folder, setup::kApplication);  // made if missing
    if (!pref) return "";
    const std::string folder = pref;
    SDL_free(pref);
    const setup::Settled s = setup::settle_user_folder(folder);
    if (s.kind == setup::Settled::kMoved)
        std::fprintf(stderr, "chr: moved the data folder %s to %s\n", s.from.c_str(), s.folder.c_str());
    else if (s.kind == setup::Settled::kMoveFailed)
        std::fprintf(stderr, "chr: %s; this start uses %s, the move is tried again at the next\n", s.error.c_str(),
                     s.folder.c_str());
    return s.folder;
}

bool served_ask(const std::string& arg) {
    return rekit::sdl::serves_setup({arg});  // every --<verb> but the screen's (--then-play, a start option), an unknown one too
}

int serve_game_setup(const std::vector<std::string>& args, const std::string& data_dir, const std::string& builtin) {
#if !defined(_WIN32)
    std::signal(SIGPIPE, SIG_IGN);  // a launcher that has gone: the work goes on
#endif
    if (const std::string why = wrong_ask(args); !why.empty()) return refuse_ask(why);
    if (const std::string why = hook_without_folder(); !why.empty()) return refuse_ask(why);
    try {
        std::string user = data_dir;
        if (const char* env = std::getenv("CHR_DATA_DIR"); user.empty() && env) user = env;
        if (user.empty()) user = settled_user_folder();
        if (user.empty())
            return refuse_ask(std::string("There is no folder for the player's files (") + SDL_GetError() + ").");
        rekit::sdl::SetupOptions o;
        o.hidden = true, o.user_folder = user, o.default_out = game_install(user), o.program_dir = program_dir();
        const std::vector<std::string> known{setup::remembered_folder(user), builtin, game_install(user)};
        if (args[0] == "--copies") {  // the copy in use, as a start would take it (never the search's)
            bool searched = false;
            o.in_use = setup::find_install(known, user, program_dir(), &searched);
            if (searched) o.in_use.clear();
        }
        const rekit::sdl::SetupResult r = rekit::sdl::serve_setup(kit_game(user, known), o, args);
        settle_game_folder(r.install_dir);
        if (!r.install_dir.empty() && setup::remembered_folder(user) != r.install_dir &&
            !setup::remember_folder(user, r.install_dir))
            std::fprintf(stderr, "setup: couldn't save the game folder in %s\n", setup::kSettingsFile);
        return r.exit;
    } catch (const std::exception& e) {
        return refuse_ask(std::string("The setup failed: ") + e.what());
    }
}

int resolve_game(SetupMode mode, bool scripted, const std::string& builtin, const std::string& user,
                 std::string* folder) {
    const bool setup_only = mode == SetupMode::setup_only;
    repoint_old_user_folder(user);
    move_old_install(user);
    const std::vector<std::string> known{setup::remembered_folder(user), builtin, game_install(user)};
    rekit::sdl::unattended() = [scripted] { return setup_unattended(scripted); };
    std::string game;
    bool searched = false;
    const std::string found = setup::find_install(known, user, program_dir(), &searched);
    // A copy with files missing is never played (finding 2): the setup opens on it.
    std::string lacking;
    if (mode == SetupMode::play && !found.empty() && !searched) {
        const setup::Check c = setup::check_install(found);
        if (c.state == rekit::Status::kReady) game = found;
        else {
            for (const std::string& m : c.missing) lacking += (lacking.empty() ? "" : "; ") + m;
            std::fprintf(stderr, "setup: %s is not played: %s\n", found.c_str(), lacking.empty() ? "it is not ready" : lacking.c_str());
        }
    }
    const bool chosen = game.empty();  // by the setup this start: remembered
    // A test's stand-in for the player's pick: walked and copied in with no screen.
    if (const char* pick = std::getenv("CHR_SETUP_PICK"); game.empty() && pick && *pick) {
        std::string why;
        game = take_copy(pick, user, &why);
        if (game.empty()) return say_error(setup_only, why), rekit::kSetupFailed;
    }
    // A check's hidden screen (REKIT_SETUP_FRAMES, the kit's hooks driving it;
    // still no picker), else none unattended.
    const bool checked = std::getenv("REKIT_SETUP_FRAMES") != nullptr;
    if (game.empty() && setup_unattended(scripted) && !checked) {
        say_error(setup_only, lacking.empty() ? "No copy of " + std::string(setup::kTitle) + " is set up, and no player is at this run."
                                              : "The copy in " + found + " can't be played (" + lacking + "), and no player is at this run.");
        return setup_only ? rekit::kSetupFailed : rekit::kSetupCancelled;
    }
    if (game.empty()) {
        int exit = rekit::kSetupCancelled;
        game = run_screen(setup_only, scripted, found, searched, user, &exit);
        if (game.empty()) {
            if (exit == rekit::kSetupCancelled) std::printf("setup: cancelled\n");
            return exit;
        }
    }
    if (chosen && setup::remembered_folder(user) != game && !setup::remember_folder(user, game))
        std::fprintf(stderr, "setup: couldn't save the game folder in %s\n", setup::kSettingsFile);
    settle_game_folder(game);
    std::printf("setup: game files %s\n", game.c_str());
    std::fflush(stdout);
    *folder = game;
    return rekit::kSetupReady;
}

// The old installs' note for the menu's corner, from this start's clear.
std::string& start_note() {
    static std::string note;
    return note;
}

void clear_old_installs(const std::string& user, bool own_folder) {
    static bool done = false;
    if (done) return;
    done = true;
    std::vector<std::string> folders;
    if (const char* list = std::getenv("CHR_OLD_INSTALL_FOLDERS"); list && *list) {
        const std::string all = list;
        for (size_t at = 0; at <= all.size();) {
            const size_t end = std::min(all.find(';', at), all.size());
            if (end > at) folders.push_back(all.substr(at, end - at));
            at = end + 1;
        }
    } else if (own_folder || std::getenv("RE_KIT_TEST")) {
        std::fprintf(stderr, "setup: old installs: none looked at (%s names no folders)\n",
                     std::getenv("RE_KIT_TEST") ? "a check" : "a run with its own data folder");
        return;
    }
    const std::vector<rekit::OldInstall> results = rekit::clear_old_installs(setup::old_install_game(user, folders), program_dir());
    for (const rekit::OldInstall& r : results)
        std::fprintf(stderr, "setup: %s\n", rekit::old_install_log(r, setup::kFolderName).c_str());
    start_note() = rekit::old_install_note(user, results, setup::kFolderName);
}

}  // namespace chr::platform

namespace chr::platform {

rekit::sdl::MenuHooks menu_hooks(const std::string& game, const std::string& user, const std::string& saves,
                                 const std::string& log) {
    namespace fs = std::filesystem;
    rekit::sdl::MenuHooks h;
    h.title = setup::kTitle;
    h.version = CHR_VERSION;
    h.user_folder = user;
    h.log_file = log;
    h.files_in_use = game;
    h.report_url = "https://github.com/telltaleatheist/inception-re/issues";
    h.install = install_kind();
    h.program_dir = program_dir();  // a Mac app's Contents/Resources, an AppImage's usr/bin: where the package's record is
    h.start_note = start_note();  // earlier Setups' folders that stayed (clear_old_installs)
    // A copy set up before the kit kept records: the program's own check (setup::check_install).
    h.check_game_files = [game] {
        std::vector<std::string> problems;
        const setup::Check c = setup::check_install(game);
        if (c.state == rekit::Status::kMissing) problems.push_back(c.why.empty() ? "These are not the game's files." : c.why);
        for (const std::string& m : c.missing) problems.push_back(m);
        return problems;
    };
    // No settings of the player's but the game folder: no RESET SETTINGS.
    // UPDATES: the rebuild's releases (chi-vX.Y.Z on inception-re), found through the launcher's signed catalog;
    // before an update the saves and settings.ini are copied to Backups. A build that is no release has no version
    // to compare: no check at all (an empty repo).
    const std::string tag = setup::release_tag(CHR_VERSION);
    if (tag.empty()) return h;
    rekit::sdl::UpdateSource& u = h.update;
    u.recipe = {setup::kOriginalKey, "inception-re", "chi-v", tag, release_file(h.install)};
    u.recipe.kind = h.install;  // the signed catalog's name for this kind wins over the built-in one
    u.game_name = setup::kFolderName;
    u.old_defaults = {"Inception Rebuild"};  // every earlier Setup's {autopf}\Inception Rebuild
    u.stay = stay_names();
    u.catalogs.assign(std::begin(setup::kOriginalCatalogs), std::end(setup::kOriginalCatalogs));
    u.keys = {setup::kCatalogKey};
    // Looked for when the backup is made, not now: a slot first saved during this start is in it too.
    u.keep_now = [user, saves] { return update_keep(user, saves); };
    // The install and update counts (the kit's docs/counts.md; README, Privacy): the signed catalog's address when the
    // start's check read one, else the site's; send_counts=0 in settings.ini sends none.
    u.counts_url = "https://reverse-engineered.com/launcher/hit";
    u.counts_on = [user] { return setup::counts_on(user); };
    return h;
}

std::vector<std::string> update_keep(const std::string& user, const std::string& saves) {
    namespace fs = std::filesystem;
    std::vector<std::string> keep;
    std::error_code ec;
    for (int n = 1; n <= 6; ++n) {  // the saved games Game1 to Game6 (platform/save_files.h)
        const fs::path save = fs::path(saves) / ("Game" + std::to_string(n));
        if (fs::exists(save, ec)) keep.push_back(save.string());
    }
    const fs::path settings = fs::path(user) / setup::kSettingsFile;
    if (fs::exists(settings, ec)) keep.push_back(settings.string());
    return keep;
}

rekit::sdl::Theme menu_theme() { return theme(); }

bool moves_loose_app(int argc, bool unattended) { return argc == 1 && !unattended; }

bool moved_loose_mac_app() {
    return rekit::sdl::move_loose_mac_app_at_start(setup::kFolderKey, setup::kFolderName,
                                                   [](const std::string& line) { std::fprintf(stderr, "setup: %s\n", line.c_str()); });
}

}  // namespace chr::platform
