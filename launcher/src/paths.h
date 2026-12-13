#pragma once
// State location (AGENTS 5.4): Documents\My Games\Portal 2\{config,saves,logs,cache}.
// Documents comes from SHGetKnownFolderPath(FOLDERID_Documents), so OneDrive redirection is honoured.
#include <filesystem>
#include <optional>

namespace p2o {

struct StatePaths {
  std::filesystem::path root;
  std::filesystem::path config;
  std::filesystem::path saves;
  std::filesystem::path logs;
  std::filesystem::path cache;
};

// Resolves and creates the folders. `overrideRoot` (tests) replaces Documents\My Games\Portal 2.
std::optional<StatePaths> ResolveStatePaths(const std::filesystem::path& overrideRoot = {});

}  // namespace p2o
