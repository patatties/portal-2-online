#include "config.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace p2o {
namespace {

std::string Trim(const std::string& s) {
  const auto b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return {};
  const auto e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

int ToInt(const std::string& s, int fallback) {
  try {
    size_t used = 0;
    const int v = std::stoi(s, &used);
    return used == s.size() ? v : fallback;
  } catch (...) {
    return fallback;
  }
}

}  // namespace

const char* ToString(WindowMode m) {
  switch (m) {
    case WindowMode::Windowed: return "windowed";
    case WindowMode::Fullscreen: return "fullscreen";
    default: return "borderless";
  }
}

bool ParseWindowMode(const std::string& s, WindowMode& out) {
  if (s == "windowed") out = WindowMode::Windowed;
  else if (s == "borderless") out = WindowMode::Borderless;
  else if (s == "fullscreen") out = WindowMode::Fullscreen;
  else return false;
  return true;
}

Config LoadConfig(const fs::path& file) {
  Config cfg;
  std::ifstream f(file);
  std::string line;
  while (std::getline(f, line)) {
    line = Trim(line);
    if (line.empty() || line[0] == '#') continue;
    const auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = Trim(line.substr(0, eq));
    const std::string val = Trim(line.substr(eq + 1));
    if (key == "mode") ParseWindowMode(val, cfg.mode);
    else if (key == "width") cfg.width = (std::max)(0, ToInt(val, 0));
    else if (key == "height") cfg.height = (std::max)(0, ToInt(val, 0));
    else if (key == "game_dir") cfg.gameDir = fs::u8path(val);
    else if (key == "vulkan") cfg.vulkan = (val == "1" || val == "true");
    else if (key == "fps_max") cfg.fpsMax = (std::max)(0, ToInt(val, 0));
  }
  return cfg;
}

bool SaveConfig(const fs::path& file, const Config& cfg) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  const fs::path tmp = file.wstring() + L".tmp";
  {
    std::ofstream f(tmp, std::ios::trunc);
    if (!f) return false;
    f << "# Portal 2 Online launcher settings\n"
      << "mode=" << ToString(cfg.mode) << "\n"
      << "width=" << cfg.width << "\n"
      << "height=" << cfg.height << "\n"
      << "game_dir=" << cfg.gameDir.u8string() << "\n"
      << "vulkan=" << (cfg.vulkan ? 1 : 0) << "\n"
      << "fps_max=" << cfg.fpsMax << "\n";
    if (!f) return false;
  }
  fs::rename(tmp, file, ec);
  return !ec;
}

}  // namespace p2o
