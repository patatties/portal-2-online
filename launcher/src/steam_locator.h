#pragma once
// Finds the Steam client and the Portal 2 (AppID 620) install. Read-only: never writes to Steam or the game.
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace p2o {

inline constexpr int kPortal2AppId = 620;

struct SteamInfo {
  std::filesystem::path steamDir;  // e.g. C:\Program Files (x86)\Steam
  std::filesystem::path steamExe;  // steam.exe, may be empty if unknown
};

struct GameInstall {
  std::filesystem::path gameDir;  // folder that holds portal2.exe
  std::filesystem::path exe;      // full path to portal2.exe
  bool fromSteamLibrary = false;  // true when found through appmanifest_620.acf
};

std::optional<SteamInfo> FindSteam();

// Library roots listed in <steam>\steamapps\libraryfolders.vdf (always includes the Steam dir itself).
std::vector<std::filesystem::path> SteamLibraries(const std::filesystem::path& steamDir);

// Looks for appmanifest_620.acf in every library and resolves steamapps\common\<installdir>\portal2.exe.
std::optional<GameInstall> FindPortal2InSteam(const SteamInfo& steam);

// Validates a user-given folder (or path to portal2.exe).
std::optional<GameInstall> GameFromPath(const std::filesystem::path& p);

std::string ReadTextFile(const std::filesystem::path& p);

}  // namespace p2o
