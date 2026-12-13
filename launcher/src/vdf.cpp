#include "vdf.h"

#include <cctype>

namespace p2o::vdf {
namespace {

bool IEquals(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
}

std::string LastKey(const std::string& path) {
  const auto slash = path.rfind('/');
  return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Reads one token: a quoted string, '{', '}', or a bare word. Skips whitespace and // comments.
// Returns false at end of input. `brace` is set to '{' or '}' for brace tokens, 0 otherwise.
bool NextToken(const std::string& s, size_t& i, std::string& out, char& brace) {
  out.clear();
  brace = 0;
  for (;;) {
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    if (i + 1 < s.size() && s[i] == '/' && s[i + 1] == '/') {
      while (i < s.size() && s[i] != '\n') ++i;
      continue;
    }
    break;
  }
  if (i >= s.size()) return false;
  const char c = s[i];
  if (c == '{' || c == '}') {
    brace = c;
    ++i;
    return true;
  }
  if (c == '"') {
    ++i;
    while (i < s.size() && s[i] != '"') {
      if (s[i] == '\\' && i + 1 < s.size()) {
        const char e = s[i + 1];
        out += (e == 'n') ? '\n' : (e == 't') ? '\t' : e;
        i += 2;
      } else {
        out += s[i++];
      }
    }
    if (i < s.size()) ++i;  // closing quote
    return true;
  }
  while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '{' && s[i] != '}' &&
         s[i] != '"')
    out += s[i++];
  return true;
}

}  // namespace

std::vector<Pair> Flatten(const std::string& text) {
  std::vector<Pair> pairs;
  std::vector<std::string> stack;
  size_t i = 0;
  std::string tok, key;
  char brace = 0;
  bool haveKey = false;
  while (NextToken(text, i, tok, brace)) {
    if (brace == '{') {
      if (!haveKey) continue;  // malformed: block without a key
      stack.push_back(key);
      haveKey = false;
    } else if (brace == '}') {
      if (!stack.empty()) stack.pop_back();
      haveKey = false;
    } else if (!haveKey) {
      key = tok;
      haveKey = true;
    } else {
      std::string path;
      for (const auto& part : stack) path += part + "/";
      pairs.push_back({path + key, tok});
      haveKey = false;
    }
  }
  return pairs;
}

std::string FindFirst(const std::vector<Pair>& pairs, const std::string& key) {
  for (const auto& p : pairs)
    if (IEquals(LastKey(p.path), key)) return p.value;
  return {};
}

std::vector<std::string> FindAll(const std::vector<Pair>& pairs, const std::string& key) {
  std::vector<std::string> out;
  for (const auto& p : pairs)
    if (IEquals(LastKey(p.path), key)) out.push_back(p.value);
  return out;
}

}  // namespace p2o::vdf
