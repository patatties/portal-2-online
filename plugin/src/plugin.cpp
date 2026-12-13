// Portal 2 Online server plugin (32-bit). Loaded by the engine via addons\portal2-online.vdf
// or "plugin_load". Design follows the plugin approach of SourceAutoRecord (MIT), but this
// file is our own code; see THIRD_PARTY_NOTICES.md for anything taken over later.
#include <windows.h>

#include <cstring>

#include "features.h"
#include "source_sdk_min.h"
#include "version.h"

namespace {

using namespace p2o;

class Plugin final : public IServerPluginCallbacks {
 public:
  bool Load(CreateInterfaceFn engineFactory, CreateInterfaceFn serverFactory) override {
    if (loaded_) return false;  // engine may try to load twice
    features::Context ctx{engineFactory, serverFactory};
    features::InitFov(ctx);
    features::InitFpsCap(ctx);
    features::InitHudScale(ctx);
    features::InitVersionLabel(ctx, "mod v" P2O_VERSION_STRING);
    features::InitStateRedirect(ctx);
    features::InitLobbyUi(ctx);
    loaded_ = true;
    return true;
  }
  void Unload() override {
    features::ShutdownAll();
    loaded_ = false;
  }
  void Pause() override {}
  void UnPause() override {}
  const char* GetPluginDescription() override { return "Portal 2 Online v" P2O_VERSION_STRING; }
  void LevelInit(const char* map) override { features::OnLevelInitFov(map); }
  void ServerActivate(edict_t*, int, int) override {}
  void GameFrame(bool) override {}
  void LevelShutdown() override {}
  void ClientActive(edict_t*) override {}
  void ClientFullyConnect(edict_t*) override {}
  void ClientDisconnect(edict_t*) override {}
  void ClientPutInServer(edict_t*, const char*) override {}
  void SetCommandClient(int) override {}
  void ClientSettingsChanged(edict_t*) override {}
  PluginResult ClientConnect(bool*, edict_t*, const char*, const char*, char*, int) override {
    return PluginResult::Continue;
  }
  PluginResult ClientCommand(edict_t*, const void*) override { return PluginResult::Continue; }
  PluginResult NetworkIDValidated(const char*, const char*) override { return PluginResult::Continue; }
  void OnQueryCvarValueFinished(QueryCvarCookie, edict_t*, QueryCvarStatus, const char*, const char*) override {}
  void OnEdictAllocated(edict_t*) override {}
  void OnEdictFreed(const edict_t*) override {}

 private:
  bool loaded_ = false;
};

Plugin g_plugin;

}  // namespace

// The engine asks every plugin DLL for its callbacks through this export.
extern "C" __declspec(dllexport) void* CreateInterface(const char* name, int* returnCode) {
  if (name && std::strcmp(name, kServerPluginCallbacksVersion) == 0) {
    if (returnCode) *returnCode = 0;  // IFACE_OK
    return static_cast<IServerPluginCallbacks*>(&g_plugin);
  }
  if (returnCode) *returnCode = 1;  // IFACE_FAILED
  return nullptr;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(instance);
  return TRUE;
}
