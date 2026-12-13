#pragma once
// Command line of the launcher and the argument list it builds for portal2.exe.
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "config.h"

namespace p2o {

struct Options {
  // Values given on the command line override the saved config and are saved back,
  // except in test mode (tests never change the user's settings).
  std::optional<WindowMode> mode;
  std::optional<int> width, height;
  std::optional<std::filesystem::path> gameDir;
  std::vector<std::wstring> passthrough;  // everything after "--"

  bool test = false;            // --test: implies the three flags below, no config writes
  bool forceWindowed = false;   // --windowed
  bool mute = false;            // --mute
  bool noInputCapture = false;  // --no-input-capture
  bool dryRun = false;          // --dry-run: print what would start, start nothing
  bool direct = false;          // --direct: start portal2.exe itself instead of steam -applaunch
  bool help = false;
  bool version = false;
  std::wstring error;           // non-empty when the command line is invalid
};

Options ParseOptions(const std::vector<std::wstring>& args);

// Final settings after merging config and options (test mode applied).
Config Effective(const Config& saved, const Options& opt);

// Arguments for portal2.exe (without the exe itself).
std::vector<std::wstring> BuildGameArgs(const Config& eff, const Options& opt);

std::wstring QuoteArg(const std::wstring& a);
std::wstring JoinArgs(const std::vector<std::wstring>& args);

const wchar_t* UsageText();

}  // namespace p2o
