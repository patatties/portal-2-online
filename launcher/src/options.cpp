#include "options.h"

#include <cwchar>

namespace fs = std::filesystem;

namespace p2o {
namespace {

std::string Narrow(const std::wstring& w) {
  std::string s;
  for (wchar_t c : w) s += (c < 128) ? static_cast<char>(c) : '?';
  return s;
}

bool ParsePositive(const std::wstring& s, int& out) {
  wchar_t* end = nullptr;
  const long v = std::wcstol(s.c_str(), &end, 10);
  if (s.empty() || *end != L'\0' || v <= 0 || v > 16384) return false;
  out = static_cast<int>(v);
  return true;
}

}  // namespace

Options ParseOptions(const std::vector<std::wstring>& args) {
  Options o;
  for (size_t i = 0; i < args.size(); ++i) {
    const std::wstring& a = args[i];
    auto next = [&](std::wstring& v) {
      if (i + 1 >= args.size()) {
        o.error = L"missing value after " + a;
        return false;
      }
      v = args[++i];
      return true;
    };
    std::wstring v;
    if (a == L"--") {
      o.passthrough.assign(args.begin() + static_cast<std::ptrdiff_t>(i) + 1, args.end());
      break;
    } else if (a == L"--help" || a == L"-h" || a == L"/?") {
      o.help = true;
    } else if (a == L"--version") {
      o.version = true;
    } else if (a == L"--test") {
      o.test = true;
    } else if (a == L"--windowed") {
      o.forceWindowed = true;
    } else if (a == L"--mute") {
      o.mute = true;
    } else if (a == L"--no-input-capture") {
      o.noInputCapture = true;
    } else if (a == L"--dry-run") {
      o.dryRun = true;
    } else if (a == L"--direct") {
      o.direct = true;
    } else if (a == L"--mode") {
      if (!next(v)) break;
      WindowMode m;
      if (!ParseWindowMode(Narrow(v), m)) {
        o.error = L"--mode must be windowed, borderless or fullscreen";
        break;
      }
      o.mode = m;
    } else if (a == L"--width" || a == L"--height") {
      if (!next(v)) break;
      int n = 0;
      if (!ParsePositive(v, n)) {
        o.error = a + L" needs a positive number";
        break;
      }
      (a == L"--width" ? o.width : o.height) = n;
    } else if (a == L"--game-dir") {
      if (!next(v)) break;
      o.gameDir = fs::path(v);
    } else {
      o.error = L"unknown option: " + a;
      break;
    }
  }
  if (o.test) {
    o.forceWindowed = o.mute = o.noInputCapture = true;
  }
  return o;
}

Config Effective(const Config& saved, const Options& opt) {
  Config c = saved;
  if (opt.mode) c.mode = *opt.mode;
  if (opt.width) c.width = *opt.width;
  if (opt.height) c.height = *opt.height;
  if (opt.gameDir) c.gameDir = *opt.gameDir;
  if (opt.forceWindowed) c.mode = WindowMode::Windowed;
  if (opt.test) {
    // Small window that never covers the user's work (AGENTS 8).
    if (!opt.width) c.width = 1280;
    if (!opt.height) c.height = 720;
  }
  return c;
}

std::vector<std::wstring> BuildGameArgs(const Config& eff, const Options& opt) {
  std::vector<std::wstring> a{L"-novid"};
  switch (eff.mode) {
    case WindowMode::Windowed: a.push_back(L"-windowed"); break;
    case WindowMode::Borderless: a.push_back(L"-windowed"); a.push_back(L"-noborder"); break;
    case WindowMode::Fullscreen: a.push_back(L"-fullscreen"); break;
  }
  if (eff.width > 0 && eff.height > 0) {
    a.push_back(L"-w");
    a.push_back(std::to_wstring(eff.width));
    a.push_back(L"-h");
    a.push_back(std::to_wstring(eff.height));
  }
  if (eff.vulkan) a.push_back(L"-vulkan");
  if (opt.mute) a.push_back(L"-nosound");
  if (opt.noInputCapture) {
    // Source: no joystick/Steam Input polling. Windowed mode does not clip the cursor
    // while the window is unfocused; the game is also started without focus (see main.cpp).
    a.push_back(L"-nojoy");
  }
  if (eff.fpsMax > 0) {
    a.push_back(L"+fps_max");
    a.push_back(std::to_wstring(eff.fpsMax));
  }
  // TODO(plugin): load our server plugin without writing into the vanilla folder
  // (e.g. "+plugin_load <path>" or a -game/search-path layer). Needs the Steam build to verify.
  a.insert(a.end(), opt.passthrough.begin(), opt.passthrough.end());
  return a;
}

std::wstring QuoteArg(const std::wstring& a) {
  if (!a.empty() && a.find_first_of(L" \t\"") == std::wstring::npos) return a;
  std::wstring out = L"\"";
  size_t backslashes = 0;
  for (wchar_t c : a) {
    if (c == L'\\') {
      ++backslashes;
    } else if (c == L'"') {
      out.append(backslashes * 2 + 1, L'\\');
      out += c;
      backslashes = 0;
      continue;
    } else {
      backslashes = 0;
    }
    out += c;
  }
  out.append(backslashes, L'\\');
  out += L'"';
  return out;
}

std::wstring JoinArgs(const std::vector<std::wstring>& args) {
  std::wstring s;
  for (const auto& a : args) {
    if (!s.empty()) s += L' ';
    s += QuoteArg(a);
  }
  return s;
}

const wchar_t* UsageText() {
  return L"Portal 2 Online launcher\n"
         L"\n"
         L"  portal-2.exe [options] [-- extra portal2.exe arguments]\n"
         L"\n"
         L"  --mode windowed|borderless|fullscreen   window mode (saved)\n"
         L"  --width N --height N                    resolution (saved; default = desktop)\n"
         L"  --game-dir PATH                         Portal 2 folder (saved; default = Steam library)\n"
         L"  --direct                                start portal2.exe directly, not via steam -applaunch\n"
         L"  --dry-run                               only print what would be started\n"
         L"  --test                                  = --windowed --mute --no-input-capture, 1280x720,\n"
         L"                                            nothing saved, game starts without focus\n"
         L"  --windowed --mute --no-input-capture    the separate test flags\n"
         L"  --version, --help\n"
         L"\n"
         L"Settings: Documents\\My Games\\Portal 2\\config\\launcher.cfg\n";
}

}  // namespace p2o
