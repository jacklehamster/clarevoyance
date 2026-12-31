#pragma once
// Steam, when the game was started by it: its achievements, and nothing else. The library is looked for when the game runs
// (steam_api64.dll, libsteam_api.dylib, beside the program): it is not in this repository, and without it nothing happens.
namespace sol {
bool steamOpen();                      // false: not started by Steam, or no library
void steamTick();                      // once per picture
bool steamEarn(const char* id);        // true: it is known to Steam now, or was before
void steamClose();
}  // namespace sol
