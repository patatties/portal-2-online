// Portal 2 Online launcher (TwoFly entry: launcher/portal-2.exe).
// Finds Portal 2 (AppID 620), applies window/resolution settings and starts the game.
// Never writes into the game folder; all state lives in Documents\My Games\Portal 2\.
#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

#include "config.h"
#include "options.h"
#include "paths.h"
#include "steam_locator.h"
#include "version.h"

namespace fs = std::filesystem;
using namespace p2o;

namespace {

bool g_console = false;
std::wofstream g_log;

void Out(const std::wstring& s) {
  if (g_console) {
    DWORD written = 0;
    const std::wstring line = s + L"\n";
    WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), line.c_str(), static_cast<DWORD>(line.size()), &written, nullptr);
  }
}

void Log(const std::wstring& s) {
  if (g_log.is_open()) {
    wchar_t ts[32];
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    std::wcsftime(ts, 32, L"%Y-%m-%d %H:%M:%S", &tm);
    g_log << ts << L"  " << s << std::endl;
  }
}

int Fail(const std::wstring& msg, bool quiet) {
  Log(L"error: " + msg);
  if (g_console) Out(L"error: " + msg);
  else if (!quiet) MessageBoxW(nullptr, msg.c_str(), L"Portal 2 Online", MB_OK | MB_ICONERROR);
  return 1;
}

void DesktopSize(int& w, int& h) {
  w = GetSystemMetrics(SM_CXSCREEN);  // physical pixels: the process is PerMonitorV2-aware
  h = GetSystemMetrics(SM_CYSCREEN);
}

bool Launch(const fs::path& exe, const std::vector<std::wstring>& args, const fs::path& cwd, bool noActivate,
            bool dpiCompat) {
  std::wstring cmd = QuoteArg(exe.wstring());
  if (!args.empty()) cmd += L" " + JoinArgs(args);

  // Environment for the child: ask Windows to treat the old exe as DPI-aware, so a
  // windowed game is not bitmap-stretched (blurry) under display scaling.
  // TODO(dpi): PerMonitorV2 for the game itself needs the plugin or a proxy DLL.
  std::vector<wchar_t> env;
  if (dpiCompat) {
    wchar_t* block = GetEnvironmentStringsW();
    for (const wchar_t* p = block; *p; p += wcslen(p) + 1) {
      if (_wcsnicmp(p, L"__COMPAT_LAYER=", 15) == 0) continue;
      env.insert(env.end(), p, p + wcslen(p) + 1);
    }
    FreeEnvironmentStringsW(block);
    const std::wstring compat = L"__COMPAT_LAYER=HighDpiAware";
    env.insert(env.end(), compat.begin(), compat.end());
    env.push_back(L'\0');
    env.push_back(L'\0');
  }

  STARTUPINFOW si{sizeof(si)};
  if (noActivate) {
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWNOACTIVATE;  // tests must not steal focus (AGENTS 8)
  }
  PROCESS_INFORMATION pi{};
  std::wstring mutableCmd = cmd;
  const BOOL ok = CreateProcessW(exe.c_str(), mutableCmd.data(), nullptr, nullptr, FALSE,
                                 dpiCompat ? CREATE_UNICODE_ENVIRONMENT : 0, dpiCompat ? env.data() : nullptr,
                                 cwd.empty() ? nullptr : cwd.c_str(), &si, &pi);
  if (!ok) return false;
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  // The manifest already says PerMonitorV2; this call covers a stripped manifest.
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  g_console = AttachConsole(ATTACH_PARENT_PROCESS) != FALSE;

  int argc = 0;
  wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  std::vector<std::wstring> args(argv + 1, argv + argc);
  LocalFree(argv);

  const Options opt = ParseOptions(args);
  if (opt.help) {
    if (g_console) Out(UsageText());
    else MessageBoxW(nullptr, UsageText(), L"Portal 2 Online", MB_OK);
    return 0;
  }
  if (opt.version) {
    Out(std::wstring(L"Portal 2 Online mod v") + P2O_VERSION_STRING_W);
    return 0;
  }
  if (!opt.error.empty()) return Fail(opt.error + L"\n\n" + UsageText(), opt.test);

  const auto state = ResolveStatePaths();
  if (!state) return Fail(L"Cannot create Documents\\My Games\\Portal 2.", opt.test);
  g_log.open(state->logs / L"launcher.log", std::ios::app);
  Log(std::wstring(L"launcher v") + P2O_VERSION_STRING_W + (opt.test ? L" (test mode)" : L""));

  const fs::path cfgFile = state->config / L"launcher.cfg";
  const Config saved = LoadConfig(cfgFile);
  Config eff = Effective(saved, opt);

  // Find the game: configured/given folder first, then the Steam library.
  const auto steam = FindSteam();
  std::optional<GameInstall> game;
  if (!eff.gameDir.empty()) {
    game = GameFromPath(eff.gameDir);
    if (!game) return Fail(L"portal2.exe not found in " + eff.gameDir.wstring(), opt.test);
  } else if (steam) {
    game = FindPortal2InSteam(*steam);
  }
  if (!game)
    return Fail(L"Portal 2 (Steam AppID 620) is not installed.\n"
                L"Install it through Steam, or start with --game-dir \"<folder with portal2.exe>\".",
                opt.test);
  Log(L"game: " + game->exe.wstring());

  if (eff.width <= 0 || eff.height <= 0) DesktopSize(eff.width, eff.height);
  const auto gameArgs = BuildGameArgs(eff, opt);

  // Portal 2 has Steam DRM: Steam must run. Default route is "steam -applaunch 620", which
  // also keeps overlay/invites working. --direct (and test mode) start portal2.exe directly.
  const bool viaSteam = !opt.direct && !opt.test && steam && !steam->steamExe.empty() && game->fromSteamLibrary;
  fs::path exe;
  std::vector<std::wstring> fullArgs;
  if (viaSteam) {
    exe = steam->steamExe;
    fullArgs = {L"-applaunch", std::to_wstring(kPortal2AppId)};
    fullArgs.insert(fullArgs.end(), gameArgs.begin(), gameArgs.end());
  } else {
    exe = game->exe;
    fullArgs = gameArgs;
  }
  const std::wstring shown = QuoteArg(exe.wstring()) + L" " + JoinArgs(fullArgs);
  Log(L"start: " + shown);

  if (opt.dryRun) {
    Out(shown);
    return 0;
  }

  // Remember explicit choices (never from test runs).
  if (!opt.test && (opt.mode || opt.width || opt.height || opt.gameDir || opt.forceWindowed)) {
    Config toSave = saved;
    if (opt.mode) toSave.mode = *opt.mode;
    if (opt.forceWindowed) toSave.mode = WindowMode::Windowed;
    if (opt.width) toSave.width = *opt.width;
    if (opt.height) toSave.height = *opt.height;
    if (opt.gameDir) toSave.gameDir = game->gameDir;
    if (!SaveConfig(cfgFile, toSave)) Log(L"warning: could not save " + cfgFile.wstring());
  }

  // TODO(update): check patatties/portal-2-online releases before starting (AGENTS 6).
  if (!Launch(exe, fullArgs, viaSteam ? fs::path() : game->gameDir, opt.test, !viaSteam))
    return Fail(L"Could not start " + exe.wstring(), opt.test);
  return 0;
}
