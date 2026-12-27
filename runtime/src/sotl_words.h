// The game's text without the console's names (sotl_words.cpp).
#pragma once
#include <filesystem>

namespace sotl::words
{
    // The file to open instead of host, one of the game's: a changed copy in folder, or host itself.
    std::filesystem::path Copy(const std::filesystem::path& host, const std::filesystem::path& folder);
}
