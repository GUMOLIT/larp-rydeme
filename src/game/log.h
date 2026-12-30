// Lines in mods/LarpRydeMe.log.
#pragma once
#include <string>

#include "sdk/inc/main.h"

inline void log(const std::string& words) {
    const BOOL kept = modLog(words.c_str());
    (void)kept;
}
