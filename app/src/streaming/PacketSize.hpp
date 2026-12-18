#pragma once

// Selene: size of the video packets asked from the host. Smaller packets cost
// less to lose on a bad Wi-Fi, but there are more of them. Plain C++ for the
// host tests.

#include <array>
#include <cstddef>

namespace selene::streaming {

// Multiples of 16, as moonlight-common-c needs. The default comes first.
constexpr std::array<int, 3> kPacketSizes{1392, 1200, 1024};

// Selector position of a size; 0 (the default) when it is not offered.
constexpr int packetSizeIndex(int value) {
    for (size_t i = 0; i < kPacketSizes.size(); ++i)
        if (kPacketSizes[i] == value)
            return static_cast<int>(i);
    return 0;
}

constexpr int validPacketSize(int value) { return kPacketSizes[static_cast<size_t>(packetSizeIndex(value))]; }

} // namespace selene::streaming
