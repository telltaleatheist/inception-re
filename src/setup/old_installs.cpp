#include "setup/old_installs.h"

#include <filesystem>
#include <set>

#include <rekit/family.h>
#include <rekit/family_root.h>

#include "setup/known_files_table.h"  // generated from tools/package/known-files.txt: kKnownFilesTable

#include "setup/setup.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>
#endif

namespace chr::setup {

std::vector<std::string> old_install_folders(const std::vector<std::string>& bases, const std::string& family_root) {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    std::set<std::string> seen;
    auto add = [&](const fs::path& p) {
        const std::string s = p.lexically_normal().string();
        if (seen.insert(s).second) out.push_back(s);
    };
    for (const std::string& b : bases) {
        if (b.empty()) continue;
        add(fs::path(b) / kFolderName);
        add(fs::path(b) / rekit::family().folder / kFolderName);
    }
    if (!family_root.empty()) add(fs::path(family_root) / kFolderName);
    return out;
}

std::vector<std::string> program_files_bases() {
    std::vector<std::string> out;
#if defined(_WIN32)
    for (REFKNOWNFOLDERID id : {FOLDERID_ProgramFiles, FOLDERID_ProgramFilesX86, FOLDERID_UserProgramFiles}) {
        PWSTR w = nullptr;
        if (SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, nullptr, &w) == S_OK && w) {
            const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
            if (n > 1) {
                std::string s(static_cast<size_t>(n - 1), '\0');
                WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
                out.push_back(s);
            }
        }
        CoTaskMemFree(w);
    }
#endif
    return out;
}

const std::vector<rekit::ManifestEntry>& known_files(std::string* why) {
    static std::string error;
    static const std::vector<rekit::ManifestEntry> table = [] {
        std::vector<rekit::ManifestEntry> t;
        if (!rekit::parse_known_files(kKnownFilesTable, &t, &error)) t.clear();
        return t;
    }();
    if (why) *why = error;
    return table;
}

rekit::OldInstallGame old_install_game(const std::string& user, const std::vector<std::string>& folders) {
    rekit::OldInstallGame g;
    g.key = kFolderKey;
    g.app_ids = {kSetupAppId};
    g.user_folder = user;
    g.known_files = known_files();
    if (!folders.empty()) {
        g.folders = folders;
    } else {
        rekit::FamilyRoot root;
        g.folders = old_install_folders(program_files_bases(), rekit::read_family_root(&root) ? root.root : std::string());
    }
    return g;
}

}  // namespace chr::setup
