#pragma once
#include <windows.h>
namespace ngmv::updates {
// Startup checker returns true only after a verified Setup handoff.
bool startup();
void manual(HWND owner);
}
