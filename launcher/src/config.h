#pragma once
// Launcher settings, stored as UTF-8 key=value in My Games\Portal 2\config\launcher.cfg.
#include <filesystem>
#include <string>

namespace p2o {

enum class WindowMode { Windowed, Borderless, Fullscreen };

const char* ToString(WindowMode m);
bool ParseWindowMode(const std::string& s, WindowMode& out);

struct Config {
  WindowMode mode = WindowMode::Borderless;
  int width = 0;   // 0 = desktop resolution of the primary monitor
  int height = 0;
  std::filesystem::path gameDir;  // empty = find through Steam (appmanifest_620.acf)
  bool vulkan = false;            // pass -vulkan (DXVK path that ships with Portal 2)
  int fpsMax = 0;                 // 0 = leave the game default; >300 needs the plugin (TODO)
};

Config LoadConfig(const std::filesystem::path& file);  // missing/invalid file -> defaults
bool SaveConfig(const std::filesystem::path& file, const Config& cfg);

}  // namespace p2o
