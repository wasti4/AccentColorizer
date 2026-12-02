#pragma once
#include "framework.h"
#include <string>

bool IsWindows11();
bool IsHighContrastActive();
UINT GetPrimaryDisplayDpi();
std::wstring ReadWindowsBuild();
