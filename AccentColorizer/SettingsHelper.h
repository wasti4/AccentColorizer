#pragma once
#include "framework.h"

#include <optional>

bool IsMenuColorizationEnabled();
bool IsProgressBarColorizationEnabled();
std::optional<bool> IsStartWithWindowsEnabled(HKEY profile = HKEY_CURRENT_USER);
bool SetStartWithWindows(bool enabled, HKEY profile = HKEY_CURRENT_USER);
