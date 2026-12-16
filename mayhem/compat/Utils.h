// Case-insensitive include of Utils/utils.h (utils.cpp includes "Utils.h").
#pragma once
#include "Utils/utils.h"
namespace utils { namespace strings {
// MSVC binds temporaries to non-const references (utils.cpp passes std::string(...) to lower()).
inline std::string lower(std::string&& s) { return lower(s); }
} }
