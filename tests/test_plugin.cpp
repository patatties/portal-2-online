// Loads the plugin DLL the way the engine does (CreateInterface) and calls the safe callbacks.
#include <windows.h>

#include <cstdio>
#include <cstring>

#include "source_sdk_min.h"

int wmain(int argc, wchar_t** argv) {
  if (argc < 2) return 2;
  HMODULE dll = LoadLibraryW(argv[1]);
  if (!dll) {
    std::printf("FAIL cannot load plugin (error %lu)\n", GetLastError());
    return 1;
  }
  using Fn = void* (*)(const char*, int*);
  auto create = reinterpret_cast<Fn>(GetProcAddress(dll, "CreateInterface"));
  int failed = 0;
  if (!create) {
    std::printf("FAIL CreateInterface not exported\n");
    return 1;
  }
  int rc = -1;
  auto* cb = static_cast<IServerPluginCallbacks*>(create(kServerPluginCallbacksVersion, &rc));
  if (!cb || rc != 0) { std::printf("FAIL no ISERVERPLUGINCALLBACKS002\n"); ++failed; }
  if (create("SOMETHING_ELSE001", &rc) != nullptr || rc != 1) { std::printf("FAIL unknown interface accepted\n"); ++failed; }
  if (cb) {
    if (!cb->Load(nullptr, nullptr)) { std::printf("FAIL Load returned false\n"); ++failed; }
    if (cb->Load(nullptr, nullptr)) { std::printf("FAIL double Load accepted\n"); ++failed; }
    const char* desc = cb->GetPluginDescription();
    if (!desc || std::strncmp(desc, "Portal 2 Online v", 17) != 0) { std::printf("FAIL description\n"); ++failed; }
    else std::printf("description: %s\n", desc);
    cb->LevelInit("sp_a1_intro1");
    cb->Unload();
  }
  FreeLibrary(dll);
  std::printf(failed ? "%d check(s) failed\n" : "all checks passed\n", failed);
  return failed ? 1 : 0;
}
