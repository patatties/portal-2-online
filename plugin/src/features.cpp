#include "features.h"

// All stubs: they need signatures from the Steam build of Portal 2 (see features.h).

namespace p2o::features {

bool InitFov(const Context&) { return false; }
void OnLevelInitFov(const char*) {}
bool InitFpsCap(const Context&) { return false; }
bool InitHudScale(const Context&) { return false; }
bool InitVersionLabel(const Context&, const char*) { return false; }
bool InitStateRedirect(const Context&) { return false; }
bool InitLobbyUi(const Context&) { return false; }
void ShutdownAll() {}

}  // namespace p2o::features
