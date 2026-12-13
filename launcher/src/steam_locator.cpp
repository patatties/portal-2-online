#include "steam_locator.h"

#include <windows.h>

#include <fstream>
#include <sstream>

#include "vdf.h"

namespace fs = std::filesystem;

namespace p2o {
namespace {

std::wstring RegString(HKEY root, const wchar_t* subkey, const wchar_t* value) {
  wchar_t buf[MAX_PATH * 2] = {};
  DWORD size = sizeof(buf);
  if (RegGetValueW(root, subkey, value, RRF_RT_REG_SZ, nullptr, buf, &size) != ERROR_SUCCESS) return {};
  return buf;
}

fs::path Utf8Path(const std::string& s) { return fs::u8path(s); }

}  // namespace

std::string ReadTextFile(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return {};
  std::ostringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

std::optional<SteamInfo> FindSteam() {
  SteamInfo info;
  std::wstring dir = RegString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
  if (dir.empty())
    dir = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath");
  if (dir.empty()) return std::nullopt;
  info.steamDir = fs::path(dir).make_preferred();
  std::wstring exe = RegString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamExe");
  if (!exe.empty()) info.steamExe = fs::path(exe).make_preferred();
  else if (fs::exists(info.steamDir / L"steam.exe")) info.steamExe = info.steamDir / L"steam.exe";
  return info;
}

std::vector<fs::path> SteamLibraries(const fs::path& steamDir) {
  std::vector<fs::path> libs{steamDir};
  const auto pairs = vdf::Flatten(ReadTextFile(steamDir / L"steamapps" / L"libraryfolders.vdf"));
  for (const auto& v : vdf::FindAll(pairs, "path")) {
    fs::path p = Utf8Path(v).make_preferred();
    bool dup = false;
    for (const auto& l : libs) {
      std::error_code ec;
      if (fs::equivalent(l, p, ec) || _wcsicmp(l.c_str(), p.c_str()) == 0) dup = true;
    }
    if (!dup) libs.push_back(p);
  }
  return libs;
}

std::optional<GameInstall> FindPortal2InSteam(const SteamInfo& steam) {
  for (const auto& lib : SteamLibraries(steam.steamDir)) {
    const fs::path acf = lib / L"steamapps" / (L"appmanifest_" + std::to_wstring(kPortal2AppId) + L".acf");
    if (!fs::exists(acf)) continue;
    const auto pairs = vdf::Flatten(ReadTextFile(acf));
    std::string installdir = vdf::FindFirst(pairs, "installdir");
    if (installdir.empty()) installdir = "Portal 2";
    auto game = GameFromPath(lib / L"steamapps" / L"common" / Utf8Path(installdir));
    if (game) {
      game->fromSteamLibrary = true;
      return game;
    }
  }
  return std::nullopt;
}

std::optional<GameInstall> GameFromPath(const fs::path& p) {
  std::error_code ec;
  fs::path dir = p;
  if (_wcsicmp(p.filename().c_str(), L"portal2.exe") == 0) dir = p.parent_path();
  const fs::path exe = dir / L"portal2.exe";
  if (!fs::is_regular_file(exe, ec)) return std::nullopt;
  GameInstall g;
  g.gameDir = fs::absolute(dir, ec);
  g.exe = g.gameDir / L"portal2.exe";
  return g;
}

}  // namespace p2o
