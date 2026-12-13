#include "paths.h"

#include <windows.h>
#include <shlobj.h>

namespace fs = std::filesystem;

namespace p2o {

std::optional<StatePaths> ResolveStatePaths(const fs::path& overrideRoot) {
  StatePaths sp;
  if (!overrideRoot.empty()) {
    sp.root = overrideRoot;
  } else {
    PWSTR docs = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_CREATE, nullptr, &docs))) return std::nullopt;
    sp.root = fs::path(docs) / L"My Games" / L"Portal 2";
    CoTaskMemFree(docs);
  }
  sp.config = sp.root / L"config";
  sp.saves = sp.root / L"saves";
  sp.logs = sp.root / L"logs";
  sp.cache = sp.root / L"cache";
  std::error_code ec;
  for (const auto* d : {&sp.config, &sp.saves, &sp.logs, &sp.cache}) {
    fs::create_directories(*d, ec);
    if (ec) return std::nullopt;
  }
  return sp;
}

}  // namespace p2o
