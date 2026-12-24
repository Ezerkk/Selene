#pragma once

// Selene: tells whether the app was opened by its own HOME screen shortcut.
// Such a shortcut is an installed program (id 05...) that holds the path of the
// .nro it opens. Plain C++ for the host tests.

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

namespace selene {

// "sdmc:/Switch/App.nro", "/switch/app.nro" and the quoted form are one file.
inline std::string normalizedNroPath(std::string_view path) {
    std::string out;
    for (const char c : path) {
        if (c != '"' && static_cast<unsigned char>(c) >= ' ')
            out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    constexpr std::string_view device = "sdmc:";
    if (out.starts_with(device))
        out.erase(0, device.size());
    return out;
}

// `shortcutTarget` is the path stored in the running program, `launchPath` ours.
inline bool isOwnShortcut(uint64_t programId, std::string_view shortcutTarget, std::string_view launchPath) {
    const std::string own = normalizedNroPath(launchPath);
    return programId >> 56 == 0x05 && !own.empty() && normalizedNroPath(shortcutTarget) == own;
}

} // namespace selene
