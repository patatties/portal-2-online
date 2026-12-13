#pragma once
// Minimal reader for Valve KeyValues text files (libraryfolders.vdf, appmanifest_*.acf).
// Our own code; enough to find the Portal 2 install. Not a full KeyValues parser.
#include <string>
#include <vector>

namespace p2o::vdf {

struct Pair {
  std::string path;  // keys joined with '/', e.g. "libraryfolders/0/path"
  std::string value;
};

// Flattens all key/value pairs (strings unescaped). Never throws; bad input gives fewer pairs.
std::vector<Pair> Flatten(const std::string& text);

// First value whose last key equals `key` (case-insensitive), or "" when absent.
std::string FindFirst(const std::vector<Pair>& pairs, const std::string& key);

// All values whose last key equals `key` (case-insensitive).
std::vector<std::string> FindAll(const std::vector<Pair>& pairs, const std::string& key);

}  // namespace p2o::vdf
