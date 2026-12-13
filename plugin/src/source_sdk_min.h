#pragma once
// Minimal Source-engine declarations for a server plugin, written from the public
// plugin interface description (Valve Developer Wiki: "Server plugins").
// No Valve SDK code and never anything from the leaked Portal 2 source.
//
// TODO(vanilla): verify the vtable order of ISERVERPLUGINCALLBACKS002 against the Steam
// build of Portal 2 (the L4D/Portal 2 branch adds ClientFullyConnect after ClientActive).
// Only Load/Unload/Pause/UnPause/GetPluginDescription are order-critical for the skeleton:
// every other callback is a no-op.

struct edict_t;  // opaque
using CreateInterfaceFn = void* (*)(const char* name, int* returnCode);

enum class PluginResult : int { Continue = 0, Override, Stop };
enum class QueryCvarStatus : int { ValueIntact = 0, NotFound, NotACvar, CvarProtected };
using QueryCvarCookie = int;

inline constexpr const char* kServerPluginCallbacksVersion = "ISERVERPLUGINCALLBACKS002";

// Same order as the engine expects (thiscall vtable, 32-bit).
class IServerPluginCallbacks {
 public:
  virtual bool Load(CreateInterfaceFn interfaceFactory, CreateInterfaceFn gameServerFactory) = 0;
  virtual void Unload() = 0;
  virtual void Pause() = 0;
  virtual void UnPause() = 0;
  virtual const char* GetPluginDescription() = 0;
  virtual void LevelInit(const char* mapName) = 0;
  virtual void ServerActivate(edict_t* edictList, int edictCount, int clientMax) = 0;
  virtual void GameFrame(bool simulating) = 0;
  virtual void LevelShutdown() = 0;
  virtual void ClientActive(edict_t* entity) = 0;
  virtual void ClientFullyConnect(edict_t* entity) = 0;
  virtual void ClientDisconnect(edict_t* entity) = 0;
  virtual void ClientPutInServer(edict_t* entity, const char* playerName) = 0;
  virtual void SetCommandClient(int index) = 0;
  virtual void ClientSettingsChanged(edict_t* entity) = 0;
  virtual PluginResult ClientConnect(bool* allowConnect, edict_t* entity, const char* name, const char* address,
                                     char* reject, int maxRejectLen) = 0;
  virtual PluginResult ClientCommand(edict_t* entity, const void* args) = 0;
  virtual PluginResult NetworkIDValidated(const char* userName, const char* networkId) = 0;
  virtual void OnQueryCvarValueFinished(QueryCvarCookie cookie, edict_t* entity, QueryCvarStatus status,
                                        const char* cvarName, const char* cvarValue) = 0;
  virtual void OnEdictAllocated(edict_t* edict) = 0;
  virtual void OnEdictFreed(const edict_t* edict) = 0;
};
