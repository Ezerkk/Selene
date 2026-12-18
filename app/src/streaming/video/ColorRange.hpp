#pragma once

namespace selene::video {

// Selene: whether a decoded frame holds full range (0-255) colour.
// The Switch hardware decoder (NVTEGRA frames) labels the range wrongly, which
// is why upstream forced limited range there (lifted blacks otherwise). For
// those frames the range negotiated with the host is the truth; every other
// frame keeps the range it carries.
inline bool resolveFrameColorFull(bool frameSaysFull, bool hardwareFrame, bool requestedFull) {
    return hardwareFrame ? requestedFull : frameSaysFull;
}

} // namespace selene::video
