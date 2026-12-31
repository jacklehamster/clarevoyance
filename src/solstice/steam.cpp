#include "steam.h"
#ifdef __EMSCRIPTEN__
namespace sol { bool steamOpen() { return false; } void steamTick() {} bool steamEarn(const char*) { return false; } void steamClose() {} }
#else
#include <SDL.h>
#include <cstdio>
#include <string>
// The plain C functions of the library (steam_api_flat.h): no header of theirs is needed.
namespace sol { namespace {
#ifdef _WIN32
const char LIB[] = "steam_api64.dll";
#elif defined(__APPLE__)
const char LIB[] = "libsteam_api.dylib";
#else
const char LIB[] = "libsteam_api.so";
#endif
const int STATS_NEW = 20, STATS_OLD = 11, MESSAGE = 1024;       // the functions that give the statistics carry a version in their name
void *lib = nullptr, *stats = nullptr;
int (*init)(char*) = nullptr; void (*run)() = nullptr; void (*shut)() = nullptr; bool (*get)(void*, const char*, bool*) = nullptr; bool (*put)(void*, const char*) = nullptr; bool (*store)(void*) = nullptr;
template <class F> bool find(F& f, const char* name) { f = (F)SDL_LoadFunction(lib, name); return f != nullptr; }
}  // namespace

bool steamOpen() {
    char* base = SDL_GetBasePath(); const std::string beside = base ? base : ""; if (base) SDL_free(base);
    const std::string ways[] = {beside + LIB, beside + "../Frameworks/" + LIB}; for (const std::string& w : ways) if (FILE* f = fopen(w.c_str(), "rb")) { fclose(f); lib = SDL_LoadObject(w.c_str()); if (lib) break; }
    if (!lib) return false;
    if (!find(init, "SteamAPI_InitFlat") || !find(run, "SteamAPI_RunCallbacks") || !find(shut, "SteamAPI_Shutdown") || !find(get, "SteamAPI_ISteamUserStats_GetAchievement") || !find(put, "SteamAPI_ISteamUserStats_SetAchievement") || !find(store, "SteamAPI_ISteamUserStats_StoreStats")) { fprintf(stderr, "steam: this library is not one we know\n"); return false; }
    char why[MESSAGE] = ""; if (init(why) != 0) { fprintf(stderr, "steam: %s\n", why); return false; }
    for (int v = STATS_NEW; v >= STATS_OLD && !stats; v--) { char name[64]; snprintf(name, sizeof name, "SteamAPI_SteamUserStats_v%03d", v); void* (*at)() = nullptr; if (find(at, name)) stats = at(); }
    if (!stats) { shut(); return false; } return true; }
void steamTick() { if (stats) run(); }
bool steamEarn(const char* id) { bool has = false; if (!stats || !get(stats, id, &has)) return false; return has || (put(stats, id) && store(stats)); }
void steamClose() { if (stats) { stats = nullptr; shut(); } }
}  // namespace sol
#endif
