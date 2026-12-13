#pragma once
// Feature modules of the plugin. Everything that needs signatures/offsets from the game
// binaries is a stub until a clean Steam install of Portal 2 is available to analyse.
#include "source_sdk_min.h"

namespace p2o::features {

struct Context {
  CreateInterfaceFn engineFactory = nullptr;
  CreateInterfaceFn serverFactory = nullptr;
};

// Each Init returns false when the feature is not available (stub or signature not found);
// the plugin keeps loading either way.

// TODO(sig): FOV above the cvar limit + re-apply on every map load (ultrawide Hor+).
bool InitFov(const Context& ctx);
void OnLevelInitFov(const char* map);

// TODO(sig): fps_max above 300 without sv_cheats.
bool InitFpsCap(const Context& ctx);

// TODO(sig): HUD/crosshair scaling for >1280 px and ultrawide, menus centred 16:9.
bool InitHudScale(const Context& ctx);

// TODO(sig): small "mod vX.Y.Z" label in the main menu (AGENTS 5.3).
bool InitVersionLabel(const Context& ctx, const char* versionText);

// TODO(sig): redirect SAVE\, cfg\, console.log, screenshots to Documents\My Games\Portal 2 (AGENTS 5.4).
bool InitStateRedirect(const Context& ctx);

// TODO(net): Host/Join/invite UI on top of the existing Steam invites; friends-only lobby list.
bool InitLobbyUi(const Context& ctx);

void ShutdownAll();

}  // namespace p2o::features
