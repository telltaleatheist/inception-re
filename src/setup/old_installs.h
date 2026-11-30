#pragma once
// Earlier Setups' folders no uninstaller points to any more (re-setup-kit's old_install.h and docs/plan-old-installs.md):
// the folders this game's Setups ever defaulted to, the AppId, and the chi-v0.1.0-1.0.1 Setups' known-files table (they
// wrote no rebuild-files.sha256), for rekit::clear_old_installs at a start that plays. The Setup's own pass
// (tools/package/installer.iss, ClearOldInstall) is the same rule.
#include <string>
#include <vector>

#include <rekit/manifest.h>
#include <rekit/old_install.h>

namespace chr::setup {

// The Setup's AppId (tools/package/installer.iss's ReleaseGuid), whose registered folders are always left.
inline constexpr const char* kSetupAppId = "{11AFD380-EF35-4002-81BC-7312A6971E0F}";

// Where the Setups put the game, from `bases` (Program Files, Program Files (x86), the user's Programs folder) and the
// recorded family root ("" none): <base>/Inception Rebuild, <base>/BattleTech/Inception Rebuild, <root>/Inception
// Rebuild, each once.
std::vector<std::string> old_install_folders(const std::vector<std::string>& bases, const std::string& family_root);

// This system's bases: on Windows its Program Files, Program Files (x86) and the user's Programs folder (UTF-8); none
// elsewhere (Setups are Windows').
std::vector<std::string> program_files_bases();

// The chi-v0.1.0-1.0.1 Setups' files with every SHA-256 each had (tools/package/known-files.txt, compiled in). Empty,
// with `why`, if it can't be read (a build fault its test catches).
const std::vector<rekit::ManifestEntry>& known_files(std::string* why = nullptr);

// The game for rekit::clear_old_installs: `folders` (else this system's: old_install_folders of program_files_bases and
// the family record), the Setup's AppId, the table, the user folder for its program record.
rekit::OldInstallGame old_install_game(const std::string& user, const std::vector<std::string>& folders = {});

}  // namespace chr::setup
