// Unit tests for the launcher core. No game, no Steam, no window: safe to run anywhere.
#include <windows.h>
#include <shlobj.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "config.h"
#include "options.h"
#include "paths.h"
#include "steam_locator.h"
#include "vdf.h"

namespace fs = std::filesystem;
using namespace p2o;

static int g_failed = 0;
#define CHECK(cond)                                               \
  do {                                                            \
    if (!(cond)) {                                                \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
      ++g_failed;                                                 \
    }                                                             \
  } while (0)

static bool Has(const std::vector<std::wstring>& v, const std::wstring& s) {
  for (const auto& x : v)
    if (x == s) return true;
  return false;
}

static void TestVdf() {
  const std::string lib = R"("libraryfolders"
{
	"0"
	{
		"path"		"C:\\Program Files (x86)\\Steam"
		"apps" { "228980" "1" }
	}
	// comment
	"1"
	{
		"path"		"D:\\SteamLibrary"
		"apps" { "620" "12345" }
	}
})";
  const auto pairs = vdf::Flatten(lib);
  const auto paths = vdf::FindAll(pairs, "path");
  CHECK(paths.size() == 2);
  CHECK(paths.size() == 2 && paths[0] == "C:\\Program Files (x86)\\Steam");
  CHECK(paths.size() == 2 && paths[1] == "D:\\SteamLibrary");
  CHECK(vdf::FindFirst(pairs, "620") == "12345");

  const std::string acf = "\"AppState\"\n{\n\t\"appid\"\t\t\"620\"\n\t\"installdir\"\t\t\"Portal 2\"\n}\n";
  CHECK(vdf::FindFirst(vdf::Flatten(acf), "InstallDir") == "Portal 2");
  CHECK(vdf::Flatten("{{{ \"broken").empty());
}

static void TestOptions() {
  auto o = ParseOptions({L"--test"});
  CHECK(o.error.empty() && o.forceWindowed && o.mute && o.noInputCapture);
  Config eff = Effective(Config{}, o);
  CHECK(eff.mode == WindowMode::Windowed && eff.width == 1280 && eff.height == 720);
  auto a = BuildGameArgs(eff, o);
  CHECK(Has(a, L"-novid") && Has(a, L"-windowed") && !Has(a, L"-noborder") && Has(a, L"-nosound"));
  CHECK(Has(a, L"-w") && Has(a, L"1280") && Has(a, L"-h") && Has(a, L"720"));

  o = ParseOptions({L"--mode", L"borderless", L"--width", L"3440", L"--height", L"1440", L"--", L"+map", L"sp_a1_intro1"});
  CHECK(o.error.empty());
  a = BuildGameArgs(Effective(Config{}, o), o);
  CHECK(Has(a, L"-windowed") && Has(a, L"-noborder") && Has(a, L"3440") && Has(a, L"1440"));
  CHECK(a.size() >= 2 && a[a.size() - 2] == L"+map" && a.back() == L"sp_a1_intro1");
  CHECK(!Has(a, L"-nosound"));

  o = ParseOptions({L"--mode", L"fullscreen"});
  a = BuildGameArgs(Effective(Config{}, o), o);
  CHECK(Has(a, L"-fullscreen") && !Has(a, L"-windowed"));

  CHECK(!ParseOptions({L"--mode", L"huge"}).error.empty());
  CHECK(!ParseOptions({L"--width", L"-5"}).error.empty());
  CHECK(!ParseOptions({L"--width"}).error.empty());
  CHECK(!ParseOptions({L"--bogus"}).error.empty());

  CHECK(QuoteArg(L"plain") == L"plain");
  CHECK(QuoteArg(L"C:\\Program Files\\x") == L"\"C:\\Program Files\\x\"");
  CHECK(QuoteArg(L"a\"b") == L"\"a\\\"b\"");
  CHECK(QuoteArg(L"C:\\dir with space\\") == L"\"C:\\dir with space\\\\\"");
}

static void TestConfigAndPaths(const fs::path& tmp) {
  const auto sp = ResolveStatePaths(tmp / L"My Games" / L"Portal 2");
  CHECK(sp && fs::is_directory(sp->config) && fs::is_directory(sp->saves) && fs::is_directory(sp->logs) &&
        fs::is_directory(sp->cache));
  if (!sp) return;
  const fs::path file = sp->config / L"launcher.cfg";
  CHECK(LoadConfig(file).mode == WindowMode::Borderless);  // defaults when missing
  Config c;
  c.mode = WindowMode::Windowed;
  c.width = 2560;
  c.height = 1080;
  c.gameDir = L"D:\\Games\\Portal 2";
  c.vulkan = true;
  CHECK(SaveConfig(file, c));
  const Config r = LoadConfig(file);
  CHECK(r.mode == WindowMode::Windowed && r.width == 2560 && r.height == 1080 && r.vulkan);
  CHECK(r.gameDir == fs::path(L"D:\\Games\\Portal 2"));

  // Real Documents folder resolves (do not create anything there in tests: only query).
  wchar_t* docs = nullptr;
  CHECK(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)));
  CoTaskMemFree(docs);
}

static void TestSteamLibraryLookup(const fs::path& tmp) {
  // Fake Steam layout: library 2 holds appmanifest_620.acf and a dummy portal2.exe.
  const fs::path steam = tmp / L"Steam";
  const fs::path lib2 = tmp / L"Lib2";
  fs::create_directories(steam / L"steamapps");
  fs::create_directories(lib2 / L"steamapps" / L"common" / L"Portal 2");
  std::ofstream(steam / L"steamapps" / L"libraryfolders.vdf")
      << "\"libraryfolders\"\n{\n \"0\" { \"path\" \"" << steam.generic_string() << "\" }\n \"1\" { \"path\" \""
      << lib2.generic_string() << "\" }\n}\n";
  std::ofstream(lib2 / L"steamapps" / L"appmanifest_620.acf") << "\"AppState\" { \"appid\" \"620\" \"installdir\" \"Portal 2\" }";
  std::ofstream(lib2 / L"steamapps" / L"common" / L"Portal 2" / L"portal2.exe") << "MZ";

  CHECK(SteamLibraries(steam).size() == 2);
  SteamInfo si{steam, {}};
  const auto g = FindPortal2InSteam(si);
  CHECK(g && g->fromSteamLibrary && g->exe.filename() == L"portal2.exe");
  CHECK(GameFromPath(lib2 / L"steamapps" / L"common" / L"Portal 2" / L"portal2.exe").has_value());
  CHECK(!GameFromPath(tmp / L"nothing-here").has_value());
}

int main() {
  wchar_t tmpBuf[MAX_PATH];
  GetTempPathW(MAX_PATH, tmpBuf);
  const fs::path tmp = fs::path(tmpBuf) / (L"p2o-tests-" + std::to_wstring(GetCurrentProcessId()));
  fs::create_directories(tmp);

  TestVdf();
  TestOptions();
  TestConfigAndPaths(tmp);
  TestSteamLibraryLookup(tmp);

  std::error_code ec;
  fs::remove_all(tmp, ec);
  std::printf(g_failed ? "%d check(s) failed\n" : "all checks passed\n", g_failed);
  return g_failed ? 1 : 0;
}
